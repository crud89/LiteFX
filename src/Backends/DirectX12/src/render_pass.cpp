#include <litefx/backends/dx12.hpp>
#include <litefx/backends/dx12_builders.hpp>

#if defined(LITEFX_BUILD_SUPPORT_DEBUG_MARKERS) && defined(LITEFX_BUILD_WITH_PIX_RUNTIME)
#include <pix3.h>
#endif // defined(LITEFX_BUILD_SUPPORT_DEBUG_MARKERS) && defined(LITEFX_BUILD_WITH_PIX_RUNTIME)

#include <array>

using namespace LiteFX::Rendering::Backends;

// ------------------------------------------------------------------------------------------------
// Implementation.
// ------------------------------------------------------------------------------------------------

class DirectX12RenderPass::DirectX12RenderPassImpl {
public:
    friend class DirectX12RenderPassBuilder;
    friend class DirectX12RenderPass;
    using RenderPassContext = Tuple<Array<D3D12_RENDER_PASS_RENDER_TARGET_DESC>, Optional<D3D12_RENDER_PASS_DEPTH_STENCIL_DESC>, UInt32, UInt32>;

private:
    Array<RenderTarget> m_renderTargets;
    Array<RenderPassDependency> m_inputAttachments;
    Dictionary<const IFrameBuffer*, size_t> m_frameBufferTokens;
    Dictionary<const IFrameBuffer*, Array<SharedPtr<DirectX12CommandBuffer>>> m_secondaryCommandBuffers;
    SharedPtr<const DirectX12CommandBuffer> m_activeCommandBuffer{};
    bool m_external{ false };
    UInt32 m_secondaryCommandBufferCount = 0;
    SharedPtr<const DirectX12FrameBuffer> m_activeFrameBuffer = nullptr;
    SharedPtr<const IFrameBufferView> m_activeFrameBufferView = nullptr;
    RenderPassContext m_activeContext;
    const RenderTarget* m_presentTarget = nullptr;
    const RenderTarget* m_depthStencilTarget = nullptr;
    Optional<DescriptorBindingPoint> m_inputAttachmentSamplerBinding{ };
    SharedPtr<const DirectX12Device> m_device;
    SharedPtr<const DirectX12Queue> m_queue;
    bool m_onDefaultGraphicsQueue = false;
    UInt32 m_viewMask = 0x00;

public:
    DirectX12RenderPassImpl(const DirectX12Device& device, const DirectX12Queue& queue, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding, UInt32 secondaryCommandBuffers, UInt32 viewMask) :
        m_secondaryCommandBufferCount(secondaryCommandBuffers), m_inputAttachmentSamplerBinding(inputAttachmentSamplerBinding), m_device(device.shared_from_this()), m_queue(queue.shared_from_this()), m_onDefaultGraphicsQueue(std::addressof(queue) == std::addressof(device.defaultQueue(QueueType::Graphics))), m_viewMask(viewMask)
    {
        this->mapRenderTargets(renderTargets);
        this->mapInputAttachments(inputAttachments);

        if (secondaryCommandBuffers == 0) [[unlikely]]
            LITEFX_WARNING(DIRECTX12_LOG, "Secondary command buffer count for this render pass is 0, which makes it prevents recording draw commands to this render pass.");
    }

    DirectX12RenderPassImpl(const DirectX12Device& device) :
        m_device(device.shared_from_this()), m_queue(device.defaultQueue(QueueType::Graphics).shared_from_this()), m_onDefaultGraphicsQueue(true)
    {
    }

    DirectX12RenderPassImpl(DirectX12RenderPassImpl&&) noexcept = default;
    DirectX12RenderPassImpl(const DirectX12RenderPassImpl&) = default;
    DirectX12RenderPassImpl& operator=(DirectX12RenderPassImpl&&) noexcept = default;
    DirectX12RenderPassImpl& operator=(const DirectX12RenderPassImpl&) = default;

    ~DirectX12RenderPassImpl() noexcept
    {
        // Stop listening to frame buffer events.
        for (auto [frameBuffer, token] : m_frameBufferTokens)
            frameBuffer->released -= token;
    }

public:
    void mapRenderTargets(Span<RenderTarget> renderTargets)
    {
        m_renderTargets.assign(std::begin(renderTargets), std::end(renderTargets));
        std::ranges::sort(m_renderTargets, [](const auto& a, const auto& b) { return a.location() < b.location(); });

        if (auto match = std::ranges::find_if(m_renderTargets, [](const RenderTarget& renderTarget) { return renderTarget.type() == RenderTargetType::Present; }); match != m_renderTargets.end())
            m_presentTarget = std::addressof(*match);
        else
            m_presentTarget = nullptr;

        if (auto match = std::ranges::find_if(m_renderTargets, [](const RenderTarget& renderTarget) { return renderTarget.type() == RenderTargetType::DepthStencil; }); match != m_renderTargets.end())
            m_depthStencilTarget = std::addressof(*match);
        else
            m_depthStencilTarget = nullptr;

        // TODO: If there is a present target, we need to check if the provided queue can actually present on the surface. Currently, 
        //       we simply check if the queue is the same as the swap chain queue (which is the default graphics queue).
        if (m_presentTarget != nullptr && !m_onDefaultGraphicsQueue) [[unlikely]]
            throw InvalidArgumentException("renderTargets", "A render pass with a present target must be executed on the default graphics queue.");
    }

    void mapInputAttachments(Span<RenderPassDependency> inputAttachments)
    {
        m_inputAttachments.assign(std::begin(inputAttachments), std::end(inputAttachments));
    }

    void registerFrameBuffer([[maybe_unused]] const DirectX12RenderPass& renderPass, const DirectX12FrameBuffer& frameBuffer)
    {
        // If the frame buffer is not yet registered, do so by listening for its release.
        auto interfacePointer = static_cast<const IFrameBuffer*>(&frameBuffer);

        if (!m_frameBufferTokens.contains(interfacePointer)) [[unlikely]]
            m_frameBufferTokens[interfacePointer] = frameBuffer.released.add(std::bind(&DirectX12RenderPassImpl::onFrameBufferRelease, this, std::placeholders::_1, std::placeholders::_2));

        // Store the active frame buffer pointer.
        m_activeFrameBuffer = frameBuffer.shared_from_this();
    }

    void onFrameBufferRelease(const void* sender, const IFrameBuffer::ReleasedEventArgs& /*args*/)
    {
        // Obtain the interface pointer and release all resources bound to the frame buffer.
        auto interfacePointer = static_cast<const IFrameBuffer*>(sender);

        if (static_cast<const IFrameBuffer*>(m_activeFrameBuffer.get()) == interfacePointer) [[unlikely]]
            throw RuntimeException("A frame buffer that is currently in use on a render pass cannot be released.");

        m_secondaryCommandBuffers.erase(interfacePointer);

        // Release the token.
        m_frameBufferTokens.erase(interfacePointer);
    }

    RenderPassContext& renderTargetContext(const DirectX12FrameBuffer& frameBuffer, SharedPtr<const IFrameBufferView> view)
    {
        std::get<2>(m_activeContext) = view == nullptr ? 0u : view->firstLayer();
        std::get<3>(m_activeContext) = view == nullptr ? frameBuffer.layers() : view->layers();

        std::get<0>(m_activeContext) = m_renderTargets |
            std::views::filter([](const RenderTarget& renderTarget) { return renderTarget.type() != RenderTargetType::DepthStencil; }) |
            std::views::transform([&frameBuffer, &view](const RenderTarget& renderTarget) {
                auto clearColor = std::array { renderTarget.clearValues().x(), renderTarget.clearValues().y(), renderTarget.clearValues().z(), renderTarget.clearValues().w() };
                CD3DX12_CLEAR_VALUE clearValue{ DX12::getFormat(renderTarget.format()), clearColor.data() };

                D3D12_RENDER_PASS_BEGINNING_ACCESS beginAccess = renderTarget.clearBuffer() ?
                    D3D12_RENDER_PASS_BEGINNING_ACCESS{ .Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR, .Clear = { clearValue } } :
                    D3D12_RENDER_PASS_BEGINNING_ACCESS{ D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE, { } };
                
                D3D12_RENDER_PASS_ENDING_ACCESS endAccess = renderTarget.isVolatile() ?
                    D3D12_RENDER_PASS_ENDING_ACCESS{ D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_DISCARD, {} } :
                    D3D12_RENDER_PASS_ENDING_ACCESS{ D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE, {} };

                D3D12_RENDER_PASS_RENDER_TARGET_DESC renderTargetDesc{ frameBuffer.descriptorHandle(renderTarget, view.get()), beginAccess, endAccess};

                return renderTargetDesc;
            }) | std::ranges::to<Array<D3D12_RENDER_PASS_RENDER_TARGET_DESC>>();

        if (m_depthStencilTarget == nullptr)
            std::get<1>(m_activeContext) = std::nullopt;
        else
        {
            CD3DX12_CLEAR_VALUE clearValue{ DX12::getFormat(m_depthStencilTarget->format()), m_depthStencilTarget->clearValues().x(), static_cast<UInt8>(m_depthStencilTarget->clearValues().y()) };

            D3D12_RENDER_PASS_BEGINNING_ACCESS depthBeginAccess { D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_NO_ACCESS }, stencilBeginAccess { D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_NO_ACCESS };
            D3D12_RENDER_PASS_ENDING_ACCESS depthEndAccess { D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_NO_ACCESS }, stencilEndAccess { D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_NO_ACCESS };
            
            if (::hasDepth(m_depthStencilTarget->format()))
            {
                depthBeginAccess = m_depthStencilTarget->clearBuffer() ?
                    D3D12_RENDER_PASS_BEGINNING_ACCESS{ .Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR, .Clear = { clearValue } } :
                    D3D12_RENDER_PASS_BEGINNING_ACCESS{ D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE, { } };
                depthEndAccess = m_depthStencilTarget->isVolatile() ?
                    D3D12_RENDER_PASS_ENDING_ACCESS{ D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_DISCARD, { } } :
                    D3D12_RENDER_PASS_ENDING_ACCESS{ D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE, { } };
            }

            if (::hasStencil(m_depthStencilTarget->format()))
            {
                stencilBeginAccess = m_depthStencilTarget->clearStencil() ?
                    D3D12_RENDER_PASS_BEGINNING_ACCESS{ .Type = D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_CLEAR, .Clear = { clearValue } } :
                    D3D12_RENDER_PASS_BEGINNING_ACCESS{ D3D12_RENDER_PASS_BEGINNING_ACCESS_TYPE_PRESERVE, { } };
                stencilEndAccess = m_depthStencilTarget->isVolatile() ?
                    D3D12_RENDER_PASS_ENDING_ACCESS{ D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_DISCARD, { } } :
                    D3D12_RENDER_PASS_ENDING_ACCESS{ D3D12_RENDER_PASS_ENDING_ACCESS_TYPE_PRESERVE, { } };
            }

            std::get<1>(m_activeContext) = D3D12_RENDER_PASS_DEPTH_STENCIL_DESC{ frameBuffer.descriptorHandle(*m_depthStencilTarget, view.get()), depthBeginAccess, stencilBeginAccess, depthEndAccess, stencilEndAccess };
        }

        return m_activeContext;
    }

    inline Array<SharedPtr<DirectX12CommandBuffer>>& getSecondaryCommandBuffers(const DirectX12FrameBuffer& frameBuffer)
    {
        return m_secondaryCommandBuffers.at(static_cast<const IFrameBuffer*>(&frameBuffer));
    }

    void begin(const DirectX12RenderPass& renderPass, const DirectX12FrameBuffer& frameBuffer, const DirectX12CommandBuffer& commandBuffer, bool external, const SharedPtr<const IFrameBufferView>& view)
    {
        // Only begin, if we are currently not running.
        if (m_activeFrameBuffer != nullptr) [[unlikely]]
            throw RuntimeException("Unable to begin a render pass, that is already running. End the current pass first.");

        // Register the frame buffer and store the view.
        registerFrameBuffer(renderPass, frameBuffer);
        m_activeFrameBufferView = view;

        try
        {
            // Initialize the render pass context.
            auto& context = renderTargetContext(frameBuffer, view);
            UInt32 firstLayer = std::get<2>(context);
            UInt32 layerCount = std::get<3>(context);

            // Declare render pass input transition barriers for render targets and input attachments.
            auto syncBefore = external ? PipelineStage::All : PipelineStage::None;
            auto accessBefore = external ? ResourceAccess::Common : ResourceAccess::None;
            auto layoutBefore = [external](bool clear) { return clear && !external ? ImageLayout::Undefined : ImageLayout::Common; };

            DirectX12Barrier 
                renderTargetBarrier(syncBefore, PipelineStage::RenderTarget), 
                depthStencilBarrier(syncBefore, PipelineStage::DepthStencil),
                inputAttachmentBarrier(syncBefore, PipelineStage::Pixel);

            std::ranges::for_each(m_renderTargets, [&](const RenderTarget& renderTarget) {
                auto& image = frameBuffer[renderTarget]; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

                if (renderTarget.type() == RenderTargetType::DepthStencil) {
                    if (hasDepth(renderTarget.format()))
                        depthStencilBarrier.transition(image, 0u, image.levels(), firstLayer, layerCount, 0u, accessBefore, ResourceAccess::DepthStencil, layoutBefore(renderTarget.clearBuffer()), ImageLayout::DepthWrite);
                    if (hasStencil(renderTarget.format()))
                        depthStencilBarrier.transition(image, 0u, image.levels(), firstLayer, layerCount, 1u, accessBefore, ResourceAccess::DepthStencil, layoutBefore(renderTarget.clearStencil()), ImageLayout::DepthWrite);
                }
                else
                    renderTargetBarrier.transition(image, 0u, image.levels(), firstLayer, layerCount, 0u, accessBefore, ResourceAccess::RenderTarget, layoutBefore(renderTarget.clearBuffer()), ImageLayout::RenderTarget);
            });

            std::ranges::for_each(m_inputAttachments, [&](const RenderPassDependency& dependency) {
                // Only transition the layers covered by the active view, but all planes.
                auto& image = frameBuffer[dependency.renderTarget()]; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

                for (UInt32 plane{ 0u }; plane < image.planes(); ++plane)
                    inputAttachmentBarrier.transition(image, 0u, image.levels(), firstLayer, layerCount, plane, accessBefore, ResourceAccess::ShaderRead, ImageLayout::Common, ImageLayout::ShaderResource);
            });

            commandBuffer.barrier(renderTargetBarrier);
            commandBuffer.barrier(depthStencilBarrier);
            commandBuffer.barrier(inputAttachmentBarrier);

            // NOLINTBEGIN(bugprone-unchecked-optional-access)
            // Create the secondary command buffers.
            auto interfacePointer = static_cast<const IFrameBuffer*>(&frameBuffer);
            m_secondaryCommandBuffers[interfacePointer] = std::views::iota(0u, m_secondaryCommandBufferCount) 
                | std::views::transform([&]([[maybe_unused]] UInt32 i) {
                    auto secondaryCommandBuffer = m_queue->createCommandBuffer();
#ifndef NDEBUG
                    std::as_const(*secondaryCommandBuffer).handle()->SetName(Widen(std::format("{0} Secondary Commands {1}", renderPass.name(), i)).c_str());
#endif
                    std::as_const(*secondaryCommandBuffer).handle()->BeginRenderPass(static_cast<UINT>(std::get<0>(context).size()), std::get<0>(context).data(), std::get<1>(context).has_value() ? &std::get<1>(context).value() : nullptr, D3D12_RENDER_PASS_FLAG_SUSPENDING_PASS | D3D12_RENDER_PASS_FLAG_RESUMING_PASS);
                    std::as_const(*secondaryCommandBuffer).handle()->SetViewInstanceMask(m_viewMask);
                    return secondaryCommandBuffer;
                }) | std::ranges::to<Array<SharedPtr<DirectX12CommandBuffer>>>();

            // Begin a suspending render pass for the transition and a suspend-the-resume render pass on each command buffer of the frame buffer.
            commandBuffer.handle()->BeginRenderPass(static_cast<UINT>(std::get<0>(context).size()), std::get<0>(context).data(), std::get<1>(context).has_value() ? &std::get<1>(context).value() : nullptr, D3D12_RENDER_PASS_FLAG_SUSPENDING_PASS);
            commandBuffer.handle()->EndRenderPass();
            // NOLINTEND(bugprone-unchecked-optional-access)

            // Store the primary command buffer.
            m_activeCommandBuffer = commandBuffer.shared_from_this();
            m_external = external;

            // Publish beginning event.
            renderPass.beginning(&renderPass, { frameBuffer });

            if (!external && !renderPass.name().empty())
                m_queue->beginDebugRegion(std::format("{0} Render Pass", renderPass.name()));
        }
        catch (...)
        {
            m_activeFrameBuffer.reset();
            m_activeFrameBufferView.reset();
            m_external = false;
            throw;
        }
    }
};

// ------------------------------------------------------------------------------------------------
// Interface.
// ------------------------------------------------------------------------------------------------

DirectX12RenderPass::DirectX12RenderPass(const DirectX12Device& device, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding, UInt32 secondaryCommandBuffers, UInt32 viewMask) :
    DirectX12RenderPass(device, device.defaultQueue(QueueType::Graphics), renderTargets, inputAttachments, inputAttachmentSamplerBinding, secondaryCommandBuffers, viewMask)
{
}

DirectX12RenderPass::DirectX12RenderPass(const DirectX12Device& device, const String& name, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding, UInt32 secondaryCommandBuffers, UInt32 viewMask) :
    DirectX12RenderPass(device, name, device.defaultQueue(QueueType::Graphics), renderTargets, inputAttachments, inputAttachmentSamplerBinding, secondaryCommandBuffers, viewMask)
{
}

DirectX12RenderPass::DirectX12RenderPass(const DirectX12Device& device, const DirectX12Queue& queue, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding, UInt32 secondaryCommandBuffers, UInt32 viewMask) :
    m_impl(device, queue, renderTargets, inputAttachments, inputAttachmentSamplerBinding, secondaryCommandBuffers, viewMask)
{
}

DirectX12RenderPass::DirectX12RenderPass(const DirectX12Device& device, const String& name, const DirectX12Queue& queue, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding, UInt32 secondaryCommandBuffers, UInt32 viewMask) :
    DirectX12RenderPass(device, queue, renderTargets, inputAttachments, inputAttachmentSamplerBinding, secondaryCommandBuffers, viewMask)
{
    if (!name.empty())
        this->name() = name;
}

DirectX12RenderPass::DirectX12RenderPass(const DirectX12Device& device, const String& name) :
    m_impl(device)
{
    if (!name.empty())
        this->name() = name;
}

DirectX12RenderPass::~DirectX12RenderPass() noexcept = default;

const DirectX12Device& DirectX12RenderPass::device() const noexcept
{
    return *m_impl->m_device;
}

SharedPtr<const DirectX12FrameBuffer> DirectX12RenderPass::activeFrameBuffer() const noexcept
{
    return m_impl->m_activeFrameBuffer;
}

SharedPtr<const IFrameBufferView> DirectX12RenderPass::activeFrameBufferView() const noexcept
{
    return m_impl->m_activeFrameBufferView;
}

const DirectX12Queue& DirectX12RenderPass::commandQueue() const noexcept 
{
    return *m_impl->m_queue;
}

SharedPtr<const DirectX12CommandBuffer> DirectX12RenderPass::commandBuffer(UInt32 index) const
{
    if (m_impl->m_activeFrameBuffer == nullptr) [[unlikely]]
        throw RuntimeException("Unable to lookup command buffers on a render pass that has not been begun.");

    if (index >= m_impl->m_secondaryCommandBufferCount) [[unlikely]]
        throw ArgumentOutOfRangeException("index", std::make_pair(0u, m_impl->m_secondaryCommandBufferCount), index, "The render pass only contains {0} command buffers, but an index of {1} has been provided.", m_impl->m_secondaryCommandBufferCount, index);

    return m_impl->m_secondaryCommandBuffers.at(m_impl->m_activeFrameBuffer.get()).at(index);
}

Enumerable<SharedPtr<const DirectX12CommandBuffer>> DirectX12RenderPass::commandBuffers() const
{
    if (m_impl->m_secondaryCommandBufferCount == 0u || m_impl->m_activeFrameBuffer == nullptr)
    {
        static const Array<SharedPtr<const DirectX12CommandBuffer>> _empty { };
        return _empty;
    }
    else
    {
        return m_impl->m_secondaryCommandBuffers.at(m_impl->m_activeFrameBuffer.get());
    }
}

UInt32 DirectX12RenderPass::secondaryCommandBuffers() const noexcept
{
    return m_impl->m_secondaryCommandBufferCount;
}

const Array<RenderTarget>& DirectX12RenderPass::renderTargets() const noexcept
{
    return m_impl->m_renderTargets;
}

const RenderTarget& DirectX12RenderPass::renderTarget(UInt32 location) const
{
    if (auto match = std::ranges::find_if(m_impl->m_renderTargets, [&location](const RenderTarget& renderTarget) { return renderTarget.location() == location; }); match != m_impl->m_renderTargets.end())
        return *match;

    throw InvalidArgumentException("location", "No render target is mapped to location {0} in this render pass.", location);
}

bool DirectX12RenderPass::hasPresentTarget() const noexcept
{
    return m_impl->m_presentTarget != nullptr;
}

const Array<RenderPassDependency>& DirectX12RenderPass::inputAttachments() const noexcept
{
    return m_impl->m_inputAttachments;
}

const RenderPassDependency& DirectX12RenderPass::inputAttachment(UInt32 location) const 
{
    if (location >= m_impl->m_inputAttachments.size()) [[unlikely]]
        throw ArgumentOutOfRangeException("location", std::make_pair(0uz, m_impl->m_inputAttachments.size()), static_cast<size_t>(location), "The render pass does not contain an input attachment at location {0}.", location);

    return m_impl->m_inputAttachments[location]; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
}

const Optional<DescriptorBindingPoint>& DirectX12RenderPass::inputAttachmentSamplerBinding() const noexcept 
{
    return m_impl->m_inputAttachmentSamplerBinding;
}

UInt32 DirectX12RenderPass::viewMask() const noexcept
{
    return m_impl->m_viewMask;
}

void DirectX12RenderPass::begin(const DirectX12FrameBuffer& frameBuffer, SharedPtr<const IFrameBufferView> view) const
{
    // Create the primary command buffer for the render pass.
    auto primaryCommandBuffer = m_impl->m_queue->createCommandBuffer(false);

#ifndef NDEBUG
    std::as_const(*primaryCommandBuffer).handle()->SetName(Widen(std::format("{0} Primary Commands", this->name())).c_str());
#endif

    m_impl->begin(*this, frameBuffer, *primaryCommandBuffer, false, view);
}

void DirectX12RenderPass::begin(const DirectX12FrameBuffer& frameBuffer, const DirectX12CommandBuffer& commandBuffer, SharedPtr<const IFrameBufferView> view) const
{
    if (commandBuffer.secondary() || !commandBuffer.recording()) [[unlikely]]
        throw InvalidArgumentException("commandBuffer", "The command buffer must be a primary command buffer that is still recording.");

    if (commandBuffer.queue().get() != m_impl->m_queue.get()) [[unlikely]]
        throw InvalidArgumentException("commandBuffer", "The command buffer must be created from the render pass queue.");

    m_impl->begin(*this, frameBuffer, commandBuffer, true, view);
}

UInt64 DirectX12RenderPass::end() const
{
    // Check if we are running.
    if (m_impl->m_activeFrameBuffer == nullptr)
        throw RuntimeException("Unable to end a render pass, that has not been begun. Start the render pass first.");

    // Publish ending event.
    this->ending(this, { });

    auto& frameBuffer = *m_impl->m_activeFrameBuffer;
    const auto& swapChain = m_impl->m_device->swapChain();

    // Resume and end the render pass.
    const auto& context = m_impl->m_activeContext;
    auto secondaries = m_impl->getSecondaryCommandBuffers(frameBuffer) | std::ranges::to<Array<SharedPtr<const DirectX12CommandBuffer>>>();
    std::ranges::for_each(secondaries, [](auto& commandBuffer) { std::as_const(*commandBuffer).handle()->EndRenderPass(); });

    auto commandBuffer = m_impl->m_activeCommandBuffer;
    commandBuffer->continueWith(secondaries);
    std::as_const(*commandBuffer).handle()->BeginRenderPass(static_cast<UInt32>(std::get<0>(context).size()), std::get<0>(context).data(), std::get<1>(context).has_value() ? &std::get<1>(context).value() : nullptr, D3D12_RENDER_PASS_FLAG_RESUMING_PASS); // NOLINT(bugprone-unchecked-optional-access)
    std::as_const(*commandBuffer).handle()->EndRenderPass();

    // If the present target is multi-sampled, we need to resolve it to the back buffer.
    const auto& backBufferImage = swapChain.image();
    bool requiresResolve{ this->hasPresentTarget() && frameBuffer[*m_impl->m_presentTarget].samples() > MultiSamplingLevel::x1 }; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

    // Add another barrier for the back buffer image, if required.
    auto syncAfter = m_impl->m_external ? PipelineStage::All : PipelineStage::None;
    auto accessAfter = m_impl->m_external ? ResourceAccess::Common : ResourceAccess::None;
    UInt32 firstLayer = std::get<2>(context);
    UInt32 layerCount = std::get<3>(context);

    if (requiresResolve)
    {
        auto& multiSampledImage = frameBuffer[*m_impl->m_presentTarget]; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

        DirectX12Barrier beginPresentBarrier(PipelineStage::RenderTarget, PipelineStage::Resolve);
        beginPresentBarrier.transition(backBufferImage, ResourceAccess::None, ResourceAccess::ResolveWrite, ImageLayout::Present, ImageLayout::ResolveDestination);
        beginPresentBarrier.transition(multiSampledImage, ResourceAccess::RenderTarget, ResourceAccess::ResolveRead, ImageLayout::RenderTarget, ImageLayout::ResolveSource);
        commandBuffer->barrier(beginPresentBarrier);

        std::as_const(*commandBuffer).handle()->ResolveSubresource(backBufferImage.handle().Get(), 0, multiSampledImage.handle().Get(), 0, DX12::getFormat(multiSampledImage.format()));

        // Transition the present target back to the present state.
        DirectX12Barrier endPresentBarrier(PipelineStage::Resolve, syncAfter);
        endPresentBarrier.transition(backBufferImage, ResourceAccess::ResolveWrite, accessAfter, ImageLayout::ResolveDestination, ImageLayout::Present);
        endPresentBarrier.transition(multiSampledImage, ResourceAccess::ResolveRead, accessAfter, ImageLayout::ResolveSource, ImageLayout::Common);
        commandBuffer->barrier(endPresentBarrier);
    }
    else if (this->hasPresentTarget())
    {
        auto& presentTarget = frameBuffer[*m_impl->m_presentTarget]; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

        DirectX12Barrier beginPresentBarrier(PipelineStage::RenderTarget, PipelineStage::Transfer);
        beginPresentBarrier.transition(presentTarget, ResourceAccess::RenderTarget, ResourceAccess::TransferRead, ImageLayout::RenderTarget, ImageLayout::CopySource);
        beginPresentBarrier.transition(backBufferImage, ResourceAccess::None, ResourceAccess::TransferWrite, ImageLayout::Undefined, ImageLayout::CopyDestination);
        commandBuffer->barrier(beginPresentBarrier);

        commandBuffer->transfer(presentTarget, backBufferImage);

        DirectX12Barrier endPresentBarrier(PipelineStage::Transfer, syncAfter);
        endPresentBarrier.transition(presentTarget, ResourceAccess::TransferRead, accessAfter, ImageLayout::CopySource, ImageLayout::Common);
        endPresentBarrier.transition(backBufferImage, ResourceAccess::TransferWrite, accessAfter, ImageLayout::CopyDestination, ImageLayout::Present);
        commandBuffer->barrier(endPresentBarrier);
    }

    // Transition render targets and input attachments.
    DirectX12Barrier
        colorTargetsBarrier(PipelineStage::RenderTarget, syncAfter),
        depthStencilBarrier(PipelineStage::DepthStencil, syncAfter),
        inputAttachmentBarrier(PipelineStage::Fragment, syncAfter);

    std::ranges::for_each(m_impl->m_renderTargets, [&](const RenderTarget& renderTarget) {
        // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
        auto& image = frameBuffer[renderTarget];

        if (renderTarget.type() == RenderTargetType::DepthStencil) {
            depthStencilBarrier.transition(image, 0u, image.levels(), firstLayer, layerCount, 0u, ResourceAccess::DepthStencilWrite, accessAfter, ImageLayout::DepthWrite, ImageLayout::Common);

            if (hasStencil(renderTarget.format()))
                depthStencilBarrier.transition(image, 0u, image.levels(), firstLayer, layerCount, 1u, ResourceAccess::DepthStencilWrite, accessAfter, ImageLayout::DepthWrite, ImageLayout::Common);
        }
        else if (renderTarget.type() != RenderTargetType::Present) // No need to transition the present target again.
            colorTargetsBarrier.transition(image, 0u, image.levels(), firstLayer, layerCount, 0u, ResourceAccess::RenderTarget, accessAfter, ImageLayout::RenderTarget, ImageLayout::Common);
        // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    });

    std::ranges::for_each(m_impl->m_inputAttachments, [&](const RenderPassDependency& dependency) {
        auto& image = frameBuffer[dependency.renderTarget()]; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

        for (UInt32 plane{ 0u }; plane < image.planes(); ++plane)
            inputAttachmentBarrier.transition(image, 0u, image.levels(), firstLayer, layerCount, plane, ResourceAccess::ShaderRead, accessAfter, ImageLayout::ShaderResource, ImageLayout::Common);
    });

    // Execute the barriers.
    commandBuffer->barrier(colorTargetsBarrier);
    commandBuffer->barrier(depthStencilBarrier);
    commandBuffer->barrier(inputAttachmentBarrier);

    // If there is a present target, allow the swap chain to resolve queries for the current heap.
    if (m_impl->m_presentTarget != nullptr)
        swapChain.resolveQueryHeaps(*commandBuffer);

    // The external path does not submit the command buffer, nor does it present.
    UInt64 fence{ 0ull };

    if (!m_impl->m_external)
    {
        // Submit and store the fence.
        fence = m_impl->m_queue->submit(commandBuffer);

        if (!this->name().empty())
            m_impl->m_queue->endDebugRegion();

        // NOTE: No need to wait for the fence here, since `Present` will wait for the back buffer to be ready. If we have multiple frames in flight, this will block until the first
        //       frame in the queue has been drawn and the back buffer can be written again.
        //       Instead of blocking, we could also use a wait-able swap chain (https://www.gamedev.net/forums/topic/677527-dx12-fences-and-swap-chain-present/).
        if (m_impl->m_presentTarget != nullptr)
            swapChain.present(fence);
    }

    // Reset the frame buffer.
    m_impl->m_activeFrameBuffer = nullptr;
    m_impl->m_activeFrameBufferView = nullptr;
    m_impl->m_activeCommandBuffer = nullptr;
    m_impl->m_external = false;

    // Return the last fence of the frame buffer.
    return fence;
}

#if defined(LITEFX_BUILD_DEFINE_BUILDERS)
// ------------------------------------------------------------------------------------------------
// Builder shared interface.
// ------------------------------------------------------------------------------------------------

DirectX12RenderPassBuilder::DirectX12RenderPassBuilder(const DirectX12Device& device, const String& name) :
    DirectX12RenderPassBuilder(device, 1, name)
{
}

DirectX12RenderPassBuilder::DirectX12RenderPassBuilder(const DirectX12Device& device, UInt32 commandBuffers, const String& name) :
    RenderPassBuilder(DirectX12RenderPass::create(device, name))
{
    this->state().commandBufferCount = commandBuffers;
}

DirectX12RenderPassBuilder::~DirectX12RenderPassBuilder() noexcept = default;

void DirectX12RenderPassBuilder::build()
{
    auto instance = this->instance();

    if (this->state().commandQueue != nullptr)
        instance->m_impl->m_queue = this->state().commandQueue;

    instance->m_impl->mapRenderTargets(this->state().renderTargets);
    instance->m_impl->mapInputAttachments(this->state().inputAttachments);
    instance->m_impl->m_inputAttachmentSamplerBinding = this->state().inputAttachmentSamplerBinding;
    instance->m_impl->m_secondaryCommandBufferCount = this->state().commandBufferCount;
    instance->m_impl->m_viewMask = this->state().viewMask;
}

RenderPassDependency DirectX12RenderPassBuilder::makeInputAttachment(DescriptorBindingPoint binding, const RenderTarget& renderTarget)
{
    return { renderTarget, binding };
}
#endif // defined(LITEFX_BUILD_DEFINE_BUILDERS)