#include <litefx/backends/dx12.hpp>

using namespace LiteFX::Rendering::Backends;

// ------------------------------------------------------------------------------------------------
// Frame buffer view.
// ------------------------------------------------------------------------------------------------

class DirectX12FrameBufferView : public IFrameBufferView {
    friend struct SharedObject::Allocator<DirectX12FrameBufferView>;

private:
    UInt32 m_firstLayer, m_layers;
    Dictionary<SharedPtr<const IDirectX12Image>, D3D12_CPU_DESCRIPTOR_HANDLE> m_renderTargetViews{};
    const void* m_owner;

private:
    explicit DirectX12FrameBufferView(const void* owner, UInt32 firstLayer, UInt32 layers) : 
        m_firstLayer(firstLayer), m_layers(layers), m_owner(owner)
    {
    }

public:
    DirectX12FrameBufferView(const DirectX12FrameBufferView&) = delete;
    DirectX12FrameBufferView(DirectX12FrameBufferView&&) noexcept = delete;
    DirectX12FrameBufferView& operator=(const DirectX12FrameBufferView&) = delete;
    DirectX12FrameBufferView& operator=(DirectX12FrameBufferView&&) noexcept = delete;

    ~DirectX12FrameBufferView() noexcept override = default;

public:
    static SharedPtr<DirectX12FrameBufferView> create(const void* owner, UInt32 firstLayer, UInt32 layers) {
        return SharedObject::create<DirectX12FrameBufferView>(owner, firstLayer, layers);
    }

public:
    UInt32 firstLayer() const noexcept override {
        return m_firstLayer;
    }

    UInt32 layers() const noexcept override {
        return m_layers;
    }

    Dictionary<SharedPtr<const IDirectX12Image>, D3D12_CPU_DESCRIPTOR_HANDLE>& renderTargetViews() noexcept {
        return m_renderTargetViews;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE at(const SharedPtr<const IDirectX12Image>& image) const {
        return m_renderTargetViews.at(image);
    }

    const void* owner() const noexcept {
        return m_owner;
    }

    void detach() noexcept {
        m_owner = nullptr;
    }
};

// ------------------------------------------------------------------------------------------------
// Implementation.
// ------------------------------------------------------------------------------------------------

class DirectX12FrameBuffer::DirectX12FrameBufferImpl {
public:
    friend class DirectX12FrameBuffer;

private:
    Array<SharedPtr<const IDirectX12Image>> m_images;
    ComPtr<ID3D12DescriptorHeap> m_renderTargetHeap, m_depthStencilHeap;
    Dictionary<UInt64, SharedPtr<const IDirectX12Image>> m_mappedRenderTargets;
    Size2d m_size;
    WeakPtr<const DirectX12Device> m_device;
    Optional<allocation_callback_type> m_allocationCallback;
    UInt32 m_layers;
    SharedPtr<DirectX12FrameBufferView> m_defaultView;
    Array<WeakPtr<DirectX12FrameBufferView>> m_customViews;

public:
    DirectX12FrameBufferImpl(const DirectX12Device& device, Size2d renderArea, Optional<allocation_callback_type> allocationCallback = std::nullopt, UInt32 layers = 1u) :
        m_size(std::move(renderArea)), m_device(device.weak_from_this()), m_allocationCallback(std::move(allocationCallback)), m_layers(layers)
    {
        if (layers == 0u) [[unlikely]]
            throw ArgumentOutOfRangeException("layers", "The number of layers for an image in a frame buffer must be non-zero.");

        m_defaultView = DirectX12FrameBufferView::create(this, 0u, layers);
    }

    DirectX12FrameBufferImpl(const DirectX12FrameBufferImpl&) = delete;
    DirectX12FrameBufferImpl(DirectX12FrameBufferImpl&&) noexcept = delete;
    DirectX12FrameBufferImpl& operator=(const DirectX12FrameBufferImpl&) = delete;
    DirectX12FrameBufferImpl& operator=(DirectX12FrameBufferImpl&&) noexcept = delete;

    ~DirectX12FrameBufferImpl() noexcept {
        // Detach all views that are still alive, so that they are rejected by other frame buffers.
        m_defaultView->detach();

        for (auto& customView : m_customViews)
            if (auto view = customView.lock(); view != nullptr)
                view->detach();
    }

private:
    inline SharedPtr<const IDirectX12Image> createImage(const DirectX12Device& device, Optional<UInt64> renderTargetId, const Size2d& size, ResourceUsage usage, Format format, MultiSamplingLevel samples, ImageDimensions dimensions, const String& name) const {
        // Validate cube image size.
        if (dimensions == ImageDimensions::CUBE && (m_size.width() != m_size.height())) [[unlikely]]
            throw InvalidArgumentException("dimensions", "If a cube image is added to a frame buffer, the frame buffer's size must be square.");

        if (this->m_allocationCallback.has_value()) {
            auto image = m_allocationCallback.value()(renderTargetId, size, usage, format, samples, dimensions, m_layers, name);

            if (image != nullptr)
                return image;
        }

        return device.factory().createTexture(name, format, size, dimensions, 1u, m_layers, samples, usage);
    }

public:
    void recreateViews()
    {
        // Check if the device is still valid.
        auto device = m_device.lock();

        if (device == nullptr) [[unlikely]]
            throw RuntimeException("Cannot initialize frame buffer for a released device instance.");

        // Remove expired views.
        std::erase_if(m_customViews, [](const auto& view) { return view.expired(); });

        // Create descriptor heaps for RTVs and DSVs. We create a descriptor for binding each singular layer, as well as one for binding all layers.
        UInt32 renderTargets = static_cast<UInt32>(std::ranges::count_if(m_images, [](const auto& image) { return !::hasDepth(image->format()) && !::hasStencil(image->format()); }));
        UInt32 depthStencilTargets = static_cast<UInt32>(m_images.size()) - renderTargets;

        D3D12_DESCRIPTOR_HEAP_DESC renderTargetHeapDesc = {
            .Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV,
            .NumDescriptors = renderTargets + static_cast<UInt32>(renderTargets * m_customViews.size())
        };

        D3D12_DESCRIPTOR_HEAP_DESC depthStencilHeapDesc = {
            .Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV,
            .NumDescriptors = depthStencilTargets + static_cast<UInt32>(depthStencilTargets * m_customViews.size())
        };

        UInt32 renderTargetDescriptorSize = device->handle()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
        UInt32 depthStencilDescriptorSize = device->handle()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_DSV);

        raiseIfFailed(device->handle()->CreateDescriptorHeap(&renderTargetHeapDesc, IID_PPV_ARGS(&m_renderTargetHeap)), "Unable to create render target descriptor heap.");
        CD3DX12_CPU_DESCRIPTOR_HANDLE renderTargetViewDescriptor(m_renderTargetHeap->GetCPUDescriptorHandleForHeapStart());
        raiseIfFailed(device->handle()->CreateDescriptorHeap(&depthStencilHeapDesc, IID_PPV_ARGS(&m_depthStencilHeap)), "Unable to create depth/stencil descriptor heap.");
        CD3DX12_CPU_DESCRIPTOR_HANDLE depthStencilViewDescriptor(m_depthStencilHeap->GetCPUDescriptorHandleForHeapStart());

        auto updateView = [&](SharedPtr<DirectX12FrameBufferView> view) {
            auto& renderTargetHandles = view->renderTargetViews();

            // Initialize the output attachments from render targets of the parent render pass.
            renderTargetHandles.clear();

            std::ranges::for_each(m_images, [&, i = 0, device](const auto& image) mutable {
                // Check if the device supports the multi sampling level for the render target.
                auto samples = image->samples();
                auto format = image->format();

                if (device->maximumMultiSamplingLevel(format) < samples)
                    throw RuntimeException("The image {0} with format {1} does not support {2} samples.", i, format, std::to_underlying(samples));

                if (::hasDepth(format) || ::hasStencil(format))
                {
                    D3D12_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc = { .Format = DX12::getFormat(format) };

                    if (image->layers() == 1u) {
                        depthStencilViewDesc.ViewDimension = samples == MultiSamplingLevel::x1 ? D3D12_DSV_DIMENSION_TEXTURE2D : D3D12_DSV_DIMENSION_TEXTURE2DMS;
                        depthStencilViewDesc.Texture2D = { .MipSlice = 0u }; // NOLINT(cppcoreguidelines-pro-type-union-access)
                    }
                    else {
                        depthStencilViewDesc.ViewDimension = samples == MultiSamplingLevel::x1 ? D3D12_DSV_DIMENSION_TEXTURE2DARRAY : D3D12_DSV_DIMENSION_TEXTURE2DMSARRAY;
                        depthStencilViewDesc.Texture2DArray = { .MipSlice = 0u, .FirstArraySlice = view->firstLayer(), .ArraySize = view->layers() }; // NOLINT(cppcoreguidelines-pro-type-union-access)
                    }

                    device->handle()->CreateDepthStencilView(std::as_const(*image).handle().Get(), &depthStencilViewDesc, depthStencilViewDescriptor);
                    renderTargetHandles[image] = depthStencilViewDescriptor;
                    depthStencilViewDescriptor = depthStencilViewDescriptor.Offset(static_cast<INT>(depthStencilDescriptorSize));
                }
                else
                {
                    D3D12_RENDER_TARGET_VIEW_DESC renderTargetViewDesc = { .Format = DX12::getFormat(format) };

                    if (image->layers() == 1u) {
                        renderTargetViewDesc.ViewDimension = samples == MultiSamplingLevel::x1 ? D3D12_RTV_DIMENSION_TEXTURE2D : D3D12_RTV_DIMENSION_TEXTURE2DMS;
                        renderTargetViewDesc.Texture2D = { .MipSlice = 0u, .PlaneSlice = 0u }; // NOLINT(cppcoreguidelines-pro-type-union-access)
                    }
                    else {
                        renderTargetViewDesc.ViewDimension = samples == MultiSamplingLevel::x1 ? D3D12_RTV_DIMENSION_TEXTURE2DARRAY : D3D12_RTV_DIMENSION_TEXTURE2DMSARRAY;
                        renderTargetViewDesc.Texture2DArray = { .MipSlice = 0u, .FirstArraySlice = view->firstLayer(), .ArraySize = view->layers() }; // NOLINT(cppcoreguidelines-pro-type-union-access)
                    }

                    device->handle()->CreateRenderTargetView(std::as_const(*image).handle().Get(), &renderTargetViewDesc, renderTargetViewDescriptor);
                    renderTargetHandles[image] = renderTargetViewDescriptor;
                    renderTargetViewDescriptor = renderTargetViewDescriptor.Offset(static_cast<INT>(renderTargetDescriptorSize));
                }
            });
        };

        // Update all views.
        for (auto view : std::views::iota(std::size_t{ 0 }, m_customViews.size() + 1) | std::views::transform([&](std::size_t i) { return i == 0 ? m_defaultView : m_customViews[i - 1].lock(); })) // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
            updateView(view);
    }

    void resize(const Size2d& renderArea)
    {
        // Check if the device is still valid.
        auto device = m_device.lock();

        if (device == nullptr) [[unlikely]]
            throw RuntimeException("Cannot resize frame buffer on a released device instance.");

        // Resize/Re-allocate all images.
        m_size = renderArea;

        // Recreate all resources.
        Dictionary<const IDirectX12Image*, SharedPtr<const IDirectX12Image>> imageReplacements;

        auto images = m_images | std::views::transform([&](const auto& image) {
                Optional<UInt64> renderTargetId{};

                if (auto renderTarget = std::ranges::find_if(m_mappedRenderTargets, [image](const auto& resource) { return std::get<1>(resource) == image; }); renderTarget != m_mappedRenderTargets.end())
                    renderTargetId = renderTarget->first;

                return imageReplacements[image.get()] = this->createImage(*device, renderTargetId, renderArea, image->usage(), image->format(), image->samples(), image->dimensions(), image->name());
            }) | std::views::as_rvalue | std::ranges::to<Array<SharedPtr<const IDirectX12Image>>>();

        // Update the mappings.
        std::ranges::for_each(m_mappedRenderTargets | std::views::values, [&imageReplacements](auto& image) { image = imageReplacements.at(image.get()); });

        // Store the new images.
        m_images = std::move(images);

        // Re-initialize to update heaps and descriptors.
        this->recreateViews();
    }

    SharedPtr<DirectX12FrameBufferView> createView(UInt32 firstLayer, UInt32 layers)
    {
        // Create the view instance, owned by this frame buffer.
        auto view = DirectX12FrameBufferView::create(this, firstLayer, layers);

        // Store the custom view and recreate all views.
        m_customViews.emplace_back(view);
        this->recreateViews();

        return view;
    }

    D3D12_CPU_DESCRIPTOR_HANDLE resolveRenderTargetHandle(const SharedPtr<const IDirectX12Image>& image, const IFrameBufferView* frameBufferView) const {
        // Use the default view, if no view has been provided.
        const DirectX12FrameBufferView* view = m_defaultView.get();

        if (frameBufferView != nullptr)
        {
            view = dynamic_cast<const DirectX12FrameBufferView*>(frameBufferView);

            if (view == nullptr) [[unlikely]]
                throw InvalidArgumentException("frameBufferView", "The provided frame buffer view was not created from a DirectX 12 frame buffer.");
        }

        // Check if the view belongs to the frame buffer.
        if (view->owner() != this) [[unlikely]]
            throw InvalidArgumentException("frameBufferView", "The provided frame buffer view was not created from the current frame buffer.");

        // Resolve the image.
        return view->at(image);
    }
};

// ------------------------------------------------------------------------------------------------
// Shared interface.
// ------------------------------------------------------------------------------------------------

DirectX12FrameBuffer::DirectX12FrameBuffer(const DirectX12Device& device, const Size2d& renderArea, StringView name, UInt32 layers) :
    StateResource(name), m_impl(device, renderArea, std::nullopt, layers)
{
}

DirectX12FrameBuffer::DirectX12FrameBuffer(const DirectX12Device& device, const Size2d& renderArea, allocation_callback_type allocationCallback, StringView name, UInt32 layers) :
    StateResource(name), m_impl(device, renderArea, allocationCallback, layers)
{
}

DirectX12FrameBuffer::~DirectX12FrameBuffer() noexcept = default;

D3D12_CPU_DESCRIPTOR_HANDLE DirectX12FrameBuffer::descriptorHandle(UInt32 imageIndex, const IFrameBufferView* view) const
{
    if (imageIndex >= m_impl->m_images.size()) [[unlikely]]
        throw ArgumentOutOfRangeException("imageIndex", std::make_pair(0uz, m_impl->m_images.size()), static_cast<size_t>(imageIndex), "The frame buffer does not contain an image at index {0}.", imageIndex);

    return m_impl->resolveRenderTargetHandle(m_impl->m_images[imageIndex], view); // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
}

D3D12_CPU_DESCRIPTOR_HANDLE DirectX12FrameBuffer::descriptorHandle(StringView imageName, const IFrameBufferView* view) const
{
    auto nameHash = hash(imageName);

    if (auto match = std::ranges::find_if(m_impl->m_images, [nameHash](auto& image) { return hash(image->name()) == nameHash; }); match != m_impl->m_images.end())
        return m_impl->resolveRenderTargetHandle(*match, view);
    else
        throw InvalidArgumentException("imageName", "The frame buffer does not contain an image with the name \"{0}\".", imageName);
}

D3D12_CPU_DESCRIPTOR_HANDLE DirectX12FrameBuffer::descriptorHandle(const RenderTarget& renderTarget, const IFrameBufferView* view) const
{
    if (!m_impl->m_mappedRenderTargets.contains(renderTarget.identifier())) [[unlikely]]
        throw InvalidArgumentException("renderTarget", "The frame buffer does not map an image to the provided render target \"{0}\".", renderTarget.name());

    return m_impl->resolveRenderTargetHandle(m_impl->m_mappedRenderTargets[renderTarget.identifier()], view);
}

const Size2d& DirectX12FrameBuffer::size() const noexcept
{
    return m_impl->m_size;
}

size_t DirectX12FrameBuffer::getWidth() const noexcept
{
    return m_impl->m_size.width();
}

size_t DirectX12FrameBuffer::getHeight() const noexcept
{
    return m_impl->m_size.height();
}

UInt32 DirectX12FrameBuffer::layers() const noexcept
{
    return m_impl->m_layers;
}

void DirectX12FrameBuffer::mapRenderTarget(const RenderTarget& renderTarget, UInt32 index)
{
    if (index >= m_impl->m_images.size()) [[unlikely]]
        throw ArgumentOutOfRangeException("index", std::make_pair(0uz, m_impl->m_images.size()), static_cast<size_t>(index), "The frame buffer does not contain an image at index {0}.", index);

    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    if (m_impl->m_images[index]->format() != renderTarget.format()) [[unlikely]]
        LITEFX_WARNING(DIRECTX12_LOG, "The render target format {0} does not match the image format {1} for image {2}.", renderTarget.format(), m_impl->m_images[index]->format(), index);

    m_impl->m_mappedRenderTargets[renderTarget.identifier()] = m_impl->m_images[index];
    // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
}

void DirectX12FrameBuffer::mapRenderTarget(const RenderTarget& renderTarget, StringView name)
{
    auto nameHash = hash(name);

    if (auto match = std::ranges::find_if(m_impl->m_images, [nameHash](auto& image) { return hash(image->name()) == nameHash; }); match != m_impl->m_images.end())
        this->mapRenderTarget(renderTarget, static_cast<UInt32>(std::ranges::distance(m_impl->m_images.begin(), match)));
    else
        throw InvalidArgumentException("name", "The frame buffer does not contain an image with the name \"{0}\".", name);
}

void DirectX12FrameBuffer::unmapRenderTarget(const RenderTarget& renderTarget) noexcept
{
    m_impl->m_mappedRenderTargets.erase(renderTarget.identifier());
}

const Array<SharedPtr<const IDirectX12Image>>& DirectX12FrameBuffer::images() const
{
    return m_impl->m_images;
}

const IDirectX12Image& DirectX12FrameBuffer::image(UInt32 index) const
{
    if (index >= m_impl->m_images.size()) [[unlikely]]
        throw ArgumentOutOfRangeException("index", std::make_pair(0uz, m_impl->m_images.size()), static_cast<size_t>(index), "The frame buffer does not contain an image at index {0}.", index);

    return *m_impl->m_images[index]; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
}

const IDirectX12Image& DirectX12FrameBuffer::image(const RenderTarget& renderTarget) const
{
    if (!m_impl->m_mappedRenderTargets.contains(renderTarget.identifier())) [[unlikely]]
        throw InvalidArgumentException("renderTarget", "The frame buffer does not map an image to the provided render target \"{0}\".", renderTarget.name());

    return *m_impl->m_mappedRenderTargets[renderTarget.identifier()];
}

const IDirectX12Image& DirectX12FrameBuffer::resolveImage(UInt64 hash) const
{
    if (!m_impl->m_mappedRenderTargets.contains(hash)) [[unlikely]]
        throw InvalidArgumentException("renderTarget", "The frame buffer does not map an image to the provided render target name hash \"0x{0:016X}\".", hash);

    return *m_impl->m_mappedRenderTargets[hash];
}

void DirectX12FrameBuffer::addImage(const String& name, Format format, MultiSamplingLevel samples, ResourceUsage usage, ImageDimensions dimensions)
{
    // Validate cube-map frame buffer layout.
    if (dimensions == ImageDimensions::CUBE && (m_impl->m_layers == 0u || m_impl->m_layers % 6u > 0u)) [[unlikely]] // NOLINT(cppcoreguidelines-avoid-magic-numbers)
        throw InvalidArgumentException("dimensions", "If a cube image is added to a frame buffer, the frame buffer's layer count must be a multiple of 6.");

    // Reject DIM_1 and DIM_3 images.
    if (dimensions == ImageDimensions::DIM_1 || dimensions == ImageDimensions::DIM_3) [[unlikely]]
        throw InvalidArgumentException("dimensions", "Frame buffers must only contain 2D or cube images.");

    // Check if the device is still valid.
    auto device = m_impl->m_device.lock();

    if (device == nullptr) [[unlikely]]
        throw RuntimeException("Cannot add image to frame buffer of a released device instance.");

    // Check if there's already another image with the same name.
    auto nameHash = hash(name);

    if (auto match = std::ranges::find_if(m_impl->m_images, [nameHash](auto& image) { return hash(image->name()) == nameHash; }); match != m_impl->m_images.end()) [[unlikely]]
        throw InvalidArgumentException("name", "Another image with the name {0} does already exist within the frame buffer.", name);

    // Add a new image.
    m_impl->m_images.push_back(m_impl->createImage(*device, nameHash, m_impl->m_size, usage, format, samples, dimensions, name));

    // Re-initialize to reset descriptor heaps and allocate descriptors.
    m_impl->recreateViews();
}

void DirectX12FrameBuffer::addImage(const String& name, const RenderTarget& renderTarget, MultiSamplingLevel samples, ResourceUsage usage, ImageDimensions dimensions)
{
    // Validate cube-map frame buffer layout.
    if (dimensions == ImageDimensions::CUBE && (m_impl->m_layers == 0u || m_impl->m_layers % 6u > 0u)) [[unlikely]] // NOLINT(cppcoreguidelines-avoid-magic-numbers)
        throw InvalidArgumentException("dimensions", "If a cube image is added to a frame buffer, the frame buffer's layer count must be a multiple of 6.");

    // Reject DIM_1 and DIM_3 images.
    if (dimensions == ImageDimensions::DIM_1 || dimensions == ImageDimensions::DIM_3) [[unlikely]]
        throw InvalidArgumentException("dimensions", "Frame buffers must only contain 2D or cube images.");

    // Check if the device is still valid.
    auto device = m_impl->m_device.lock();

    if (device == nullptr) [[unlikely]]
        throw RuntimeException("Cannot add image to frame buffer of a released device instance.");

    // Check if there's already another image with the same name.
    auto nameHash = hash(name);
    
    if (auto match = std::ranges::find_if(m_impl->m_images, [nameHash](auto& image) { return hash(image->name()) == nameHash; }); match != m_impl->m_images.end()) [[unlikely]]
        throw InvalidArgumentException("name", "Another image with the name {0} does already exist within the frame buffer.", name);

    // Add a new image.
    auto index = m_impl->m_images.size();
    m_impl->m_images.push_back(m_impl->createImage(*device, nameHash, m_impl->m_size, usage, renderTarget.format(), samples, dimensions, name));

    // Re-initialize to reset descriptor heaps and allocate descriptors.
    m_impl->recreateViews();

    // Map the render target to the image.
    this->mapRenderTarget(renderTarget, static_cast<UInt32>(index));
}

SharedPtr<IFrameBufferView> DirectX12FrameBuffer::createView(UInt32 firstLayer, UInt32 layers)
{
    // Validate arguments.
    if (firstLayer >= m_impl->m_layers) [[unlikely]]
        throw ArgumentOutOfRangeException("firstLayer", std::make_pair<UInt32>(0u, m_impl->m_layers), firstLayer, "The first layer index was out of range.");

    if (layers != 0u && layers > m_impl->m_layers - firstLayer) [[unlikely]]
        throw ArgumentOutOfRangeException("layers", std::make_pair<UInt32>(0u, m_impl->m_layers - firstLayer), layers, "The number of layers was out of range for the provided first layer.");

    // Create the view instance.
    return m_impl->createView(firstLayer, layers == 0u ? m_impl->m_layers - firstLayer : layers);
}

void DirectX12FrameBuffer::resize(const Size2d& renderArea)
{
    this->resizing(this, { renderArea });
    m_impl->resize(renderArea);
    this->resized(this, { renderArea });
}