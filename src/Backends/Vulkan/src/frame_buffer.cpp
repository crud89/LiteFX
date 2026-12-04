#include <litefx/backends/vulkan.hpp>

using namespace LiteFX::Rendering::Backends;

// ------------------------------------------------------------------------------------------------
// Frame buffer view.
// ------------------------------------------------------------------------------------------------

class VulkanFrameBufferView : public IFrameBufferView {
    friend struct SharedObject::Allocator<VulkanFrameBufferView>;

private:
    UInt32 m_firstLayer, m_layers;
    Dictionary<SharedPtr<const IVulkanImage>, VkImageView> m_renderTargetViews{};
    WeakPtr<const VulkanDevice> m_device;
    const void* m_owner;

private:
    explicit VulkanFrameBufferView(const VulkanDevice& device, const void* owner, UInt32 firstLayer, UInt32 layers) :
        m_firstLayer(firstLayer), m_layers(layers), m_device(device.weak_from_this()), m_owner(owner)
    {
    }

public:
    VulkanFrameBufferView(const VulkanFrameBufferView&) = delete;
    VulkanFrameBufferView(VulkanFrameBufferView&&) noexcept = delete;
    VulkanFrameBufferView& operator=(const VulkanFrameBufferView&) = delete;
    VulkanFrameBufferView& operator=(VulkanFrameBufferView&&) noexcept = delete;

    ~VulkanFrameBufferView() override { // NOLINT(bugprone-exception-escape)
        auto device = m_device.lock();

        if (device != nullptr)
            this->cleanup();
        else
            LITEFX_FATAL_ERROR(VULKAN_LOG, "Unable to release a frame buffer view from an already released device instance.");
    }

public:
    static SharedPtr<VulkanFrameBufferView> create(const VulkanDevice& device, const void* owner, UInt32 firstLayer, UInt32 layers) {
        return SharedObject::create<VulkanFrameBufferView>(device, owner, firstLayer, layers);
    }

public:
    UInt32 firstLayer() const noexcept override {
        return m_firstLayer;
    }

    UInt32 layers() const noexcept override {
        return m_layers;
    }

    Dictionary<SharedPtr<const IVulkanImage>, VkImageView>& renderTargetViews() noexcept {
        return m_renderTargetViews;
    }

    VkImageView at(const SharedPtr<const IVulkanImage>& image) const {
        return m_renderTargetViews.at(image);
    }

    const void* owner() const noexcept {
        return m_owner;
    }

    void detach() noexcept {
        m_owner = nullptr;
    }

    void cleanup() {
        auto device = m_device.lock();

        for (auto imageView : m_renderTargetViews | std::views::values)
            ::vkDestroyImageView(device->handle(), imageView, nullptr);

        m_renderTargetViews.clear();
    }
};

// ------------------------------------------------------------------------------------------------
// Implementation.
// ------------------------------------------------------------------------------------------------

class VulkanFrameBuffer::VulkanFrameBufferImpl {
public:
	friend class VulkanFrameBuffer;

private:
    Array<SharedPtr<const IVulkanImage>> m_images;
    Dictionary<UInt64, SharedPtr<const IVulkanImage>> m_mappedRenderTargets;
    WeakPtr<const VulkanDevice> m_device;
	Size2d m_size;
    Optional<allocation_callback_type> m_allocationCallback;
    UInt32 m_layers;
    SharedPtr<VulkanFrameBufferView> m_defaultView;
    Array<WeakPtr<VulkanFrameBufferView>> m_customViews;

public:
    VulkanFrameBufferImpl(const VulkanDevice& device, Size2d renderArea, Optional<allocation_callback_type> allocationCallback = std::nullopt, UInt32 layers = 1u) :
        m_device(device.weak_from_this()), m_size(std::move(renderArea)), m_allocationCallback(std::move(allocationCallback)), m_layers(layers)
	{
        if (layers == 0u) [[unlikely]]
            throw ArgumentOutOfRangeException("layers", "The number of layers for an image in a frame buffer must be non-zero.");
        
        m_defaultView = VulkanFrameBufferView::create(device, this, 0u, layers);
	}

    VulkanFrameBufferImpl(const VulkanFrameBufferImpl&) = delete;
    VulkanFrameBufferImpl(VulkanFrameBufferImpl&&) noexcept = delete;
    VulkanFrameBufferImpl& operator=(const VulkanFrameBufferImpl&) = delete;
    VulkanFrameBufferImpl& operator=(VulkanFrameBufferImpl&&) noexcept = delete;

    ~VulkanFrameBufferImpl() noexcept {
        // Detach all views that are still alive, so that they are rejected by other frame buffers.
        m_defaultView->detach();

        for (auto& customView : m_customViews)
            if (auto view = customView.lock(); view != nullptr)
                view->detach();
    }

private:
    inline SharedPtr<const IVulkanImage> createImage(const VulkanDevice& device, Optional<UInt64> renderTargetId, const Size2d& size, ResourceUsage usage, Format format, MultiSamplingLevel samples, ImageDimensions dimensions, const String& name) const {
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
    void recreateView(const VulkanDevice& device, SharedPtr<VulkanFrameBufferView> view) 
    {
        // Define a factory callback for an image view.
        auto getImageView = [&](SharedPtr<const IVulkanImage>& image, UInt32 firstLayer, UInt32 layers) -> std::pair<SharedPtr<const IVulkanImage>, VkImageView> {
            VkImageViewCreateInfo createInfo = {
                .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                .pNext = nullptr,
                .image = std::as_const(*image).handle(),
                .viewType = layers == 1 ? VK_IMAGE_VIEW_TYPE_2D : VK_IMAGE_VIEW_TYPE_2D_ARRAY,
                .format = Vk::getFormat(image->format()),
                .components = VkComponentMapping{
                    .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                    .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                    .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                    .a = VK_COMPONENT_SWIZZLE_IDENTITY
                },
                .subresourceRange = VkImageSubresourceRange{
                    .baseMipLevel = 0,
                    .levelCount = 1,
                    .baseArrayLayer = firstLayer,
                    .layerCount = layers
                }
            };

            if (!::hasDepth(image->format()) && !::hasStencil(image->format()))
                createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            else
            {
                if (::hasDepth(image->format()))
                    createInfo.subresourceRange.aspectMask |= VK_IMAGE_ASPECT_DEPTH_BIT;
                if (::hasStencil(image->format()))
                    createInfo.subresourceRange.aspectMask |= VK_IMAGE_ASPECT_STENCIL_BIT;
            }

            VkImageView imageView{};
            raiseIfFailed(::vkCreateImageView(device.handle(), &createInfo, nullptr, &imageView), "Unable to create image view.");
            return { image, imageView };
        };

        auto updateView = [&](SharedPtr<VulkanFrameBufferView> view) {
            // Cleanup the views.
            view->cleanup();

            // Create the image views for each image.
            view->renderTargetViews() = m_images
                | std::views::transform([&](auto& image) { return getImageView(image, view->firstLayer(), view->layers()); })
                | std::ranges::to<Dictionary<SharedPtr<const IVulkanImage>, VkImageView>>();
        };

        updateView(std::move(view));
    }

	void recreateViews()
	{
        // Check if the device is still valid.
        auto device = m_device.lock();

        if (device == nullptr) [[unlikely]]
            throw RuntimeException("Cannot allocate frame buffer from a released device instance.");

        // Remove expired views.
        std::erase_if(m_customViews, [](const auto& view) { return view.expired(); });
        
        // Update all views.
        for (auto view : std::views::iota(std::size_t{ 0 }, m_customViews.size() + 1) | std::views::transform([&](std::size_t i) { return i == 0 ? m_defaultView : m_customViews[i - 1].lock(); })) // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
            recreateView(*device, view);

#ifndef NDEBUG
        // Set debug names.
        std::ranges::for_each(m_images, [device](auto& image) {
            device->setDebugName(std::as_const(*image).handle(), VK_OBJECT_TYPE_IMAGE, image->name().c_str());
        });
#endif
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
        Dictionary<const IVulkanImage*, SharedPtr<const IVulkanImage>> imageReplacements;
        auto& queue = device->defaultQueue(QueueType::Graphics);
        auto commandBuffer = queue.createCommandBuffer();
        auto barrier = commandBuffer->makeBarrier(PipelineStage::None, PipelineStage::None);

        auto images = m_images 
            | std::views::transform([&](const auto& image) {
                Optional<UInt64> renderTargetId{};

                if (auto renderTarget = std::ranges::find_if(m_mappedRenderTargets, [image](const auto& resource) { return std::get<1>(resource) == image; }); renderTarget != m_mappedRenderTargets.end())
                    renderTargetId = renderTarget->first;

                auto format = image->format();
                auto newImage = this->createImage(*device, renderTargetId, renderArea, image->usage(), format, image->samples(), image->dimensions(), image->name());
                imageReplacements[image.get()] = newImage;

                barrier->transition(*newImage, ResourceAccess::None, ResourceAccess::None, ImageLayout::Undefined, ImageLayout::Common);

                return newImage;
            }) 
            | std::views::as_rvalue 
            | std::ranges::to<Array<SharedPtr<const IVulkanImage>>>();

        // Transition the image layouts into their expected states.
        commandBuffer->barrier(*barrier);
        auto fence = queue.submit(commandBuffer);

        // Update the mappings.
        std::ranges::for_each(m_mappedRenderTargets | std::views::values, [&imageReplacements](auto& image) { image = imageReplacements.at(image.get()); });

        // Store the new images.
        m_images = std::move(images);

        // Re-initialize to update heaps and descriptors.
        this->recreateViews();

        // Wait for the fence to finish.
        queue.waitFor(fence);
    }

    SharedPtr<VulkanFrameBufferView> createView(const VulkanDevice& device, UInt32 firstLayer, UInt32 layers)
    {
        // Create the view instance, owned by this frame buffer.
        auto view = VulkanFrameBufferView::create(device, this, firstLayer, layers);

        // Store the custom view and create its image views.
        m_customViews.emplace_back(view);
        this->recreateView(device, view);

        return view;
    }

    VkImageView resolveRenderTargetHandle(const SharedPtr<const IVulkanImage>& image, const IFrameBufferView* frameBufferView) const {
        // Use the default view, if no view has been provided.
        const VulkanFrameBufferView* view = m_defaultView.get();

        if (frameBufferView != nullptr)
        {
            view = dynamic_cast<const VulkanFrameBufferView*>(frameBufferView);

            if (view == nullptr) [[unlikely]]
                throw InvalidArgumentException("frameBufferView", "The provided frame buffer view was not created from a Vulkan frame buffer.");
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

VulkanFrameBuffer::VulkanFrameBuffer(const VulkanDevice& device, const Size2d& renderArea, StringView name, UInt32 layers) :
    StateResource(name), m_impl(device, renderArea, std::nullopt, layers)
{
}

VulkanFrameBuffer::VulkanFrameBuffer(const VulkanDevice& device, const Size2d& renderArea, allocation_callback_type allocationCallback, StringView name, UInt32 layers) :
    StateResource(name), m_impl(device, renderArea, allocationCallback, layers)
{
}

VulkanFrameBuffer::~VulkanFrameBuffer() noexcept = default;

VkImageView VulkanFrameBuffer::imageView(UInt32 imageIndex, const IFrameBufferView* view) const
{
    if (imageIndex >= m_impl->m_images.size()) [[unlikely]]
        throw ArgumentOutOfRangeException("imageIndex", std::make_pair(0uz, m_impl->m_images.size()), static_cast<size_t>(imageIndex), "The frame buffer does not contain an image at index {0}.", imageIndex);

    return m_impl->resolveRenderTargetHandle(m_impl->m_images[imageIndex], view); // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
}

VkImageView VulkanFrameBuffer::imageView(StringView imageName, const IFrameBufferView* view) const
{
    auto nameHash = hash(imageName);

    if (auto match = std::ranges::find_if(m_impl->m_images, [nameHash](auto& image) { return hash(image->name()) == nameHash; }); match != m_impl->m_images.end())
        return m_impl->resolveRenderTargetHandle(*match, view);
    else
        throw InvalidArgumentException("imageName", "The frame buffer does not contain an image with the name \"{0}\".", imageName);
}

VkImageView VulkanFrameBuffer::imageView(const RenderTarget& renderTarget, const IFrameBufferView* view) const
{
    if (!m_impl->m_mappedRenderTargets.contains(renderTarget.identifier())) [[unlikely]]
        throw InvalidArgumentException("renderTarget", "The frame buffer does not map an image to the provided render target \"{0}\".", renderTarget.name());

    return m_impl->resolveRenderTargetHandle(m_impl->m_mappedRenderTargets[renderTarget.identifier()], view);
}

const Size2d& VulkanFrameBuffer::size() const noexcept
{
	return m_impl->m_size;
}

size_t VulkanFrameBuffer::getWidth() const noexcept
{
	return m_impl->m_size.width();
}

size_t VulkanFrameBuffer::getHeight() const noexcept
{
	return m_impl->m_size.height();
}

UInt32 VulkanFrameBuffer::layers() const noexcept
{
	return m_impl->m_layers;
}

void VulkanFrameBuffer::mapRenderTarget(const RenderTarget& renderTarget, UInt32 index)
{
    // NOLINTBEGIN(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
    if (index >= m_impl->m_images.size()) [[unlikely]]
        throw ArgumentOutOfRangeException("index", std::make_pair(0uz, m_impl->m_images.size()), static_cast<size_t>(index), "The frame buffer does not contain an image at index {0}.", index);

    if (m_impl->m_images[index]->format() != renderTarget.format()) [[unlikely]]
        LITEFX_WARNING(VULKAN_LOG, "The render target format {0} does not match the image format {1} for image {2}.", renderTarget.format(), m_impl->m_images[index]->format(), index);

    m_impl->m_mappedRenderTargets[renderTarget.identifier()] = m_impl->m_images[index];
    // NOLINTEND(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
}

void VulkanFrameBuffer::mapRenderTarget(const RenderTarget& renderTarget, StringView name)
{
    auto nameHash = hash(name);

    if (auto match = std::ranges::find_if(m_impl->m_images, [nameHash](auto& image) { return hash(image->name()) == nameHash; }); match != m_impl->m_images.end())
        this->mapRenderTarget(renderTarget, static_cast<UInt32>(std::ranges::distance(m_impl->m_images.begin(), match)));
    else
        throw InvalidArgumentException("name", "The frame buffer does not contain an image with the name \"{0}\".", name);
}

void VulkanFrameBuffer::unmapRenderTarget(const RenderTarget& renderTarget) noexcept
{
    m_impl->m_mappedRenderTargets.erase(renderTarget.identifier());
}

const Array<SharedPtr<const IVulkanImage>>& VulkanFrameBuffer::images() const
{
    return m_impl->m_images;
}

const IVulkanImage& VulkanFrameBuffer::image(UInt32 index) const
{
    if (index >= m_impl->m_images.size())
        throw ArgumentOutOfRangeException("index", std::make_pair(0uz, m_impl->m_images.size()), static_cast<size_t>(index), "The frame buffer does not contain an image at index {0}.", index);

    return *m_impl->m_images[index]; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)
}

const IVulkanImage& VulkanFrameBuffer::image(const RenderTarget& renderTarget) const
{
    if (!m_impl->m_mappedRenderTargets.contains(renderTarget.identifier())) [[unlikely]]
        throw InvalidArgumentException("renderTarget", "The frame buffer does not map an image to the provided render target \"{0}\".", renderTarget.name());

    return *m_impl->m_mappedRenderTargets[renderTarget.identifier()];
}

const IVulkanImage& VulkanFrameBuffer::resolveImage(UInt64 hash) const
{
    if (!m_impl->m_mappedRenderTargets.contains(hash)) [[unlikely]]
        throw InvalidArgumentException("renderTarget", "The frame buffer does not map an image to the provided render target name hash \"0x{0:016X}\".", hash);

    return *m_impl->m_mappedRenderTargets[hash];
}

void VulkanFrameBuffer::addImage(const String& name, Format format, MultiSamplingLevel samples, ResourceUsage usage, ImageDimensions dimensions)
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
        throw RuntimeException("Cannot add image to frame buffer on a released device instance.");

    // Check if there's already another image with the same name.
    auto nameHash = hash(name);

    if (auto match = std::ranges::find_if(m_impl->m_images, [nameHash](auto& image) { return hash(image->name()) == nameHash; }); match != m_impl->m_images.end()) [[unlikely]]
        throw InvalidArgumentException("name", "Another image with the name {0} does already exist within the frame buffer.", name);

    // Add a new image...
    auto newImage = m_impl->createImage(*device, nameHash, m_impl->m_size, usage, format, samples, dimensions, name);
    m_impl->m_images.push_back(newImage);

    // ... and make sure it is in the right layout.
    auto& queue = device->defaultQueue(QueueType::Graphics);
    auto commandBuffer = queue.createCommandBuffer();
    auto barrier = commandBuffer->makeBarrier(PipelineStage::None, PipelineStage::None);
    barrier->transition(*newImage, ResourceAccess::None, ResourceAccess::None, ImageLayout::Undefined, ImageLayout::Common);
    commandBuffer->barrier(*barrier);
    auto fence = queue.submit(commandBuffer);

    // Re-initialize to reset descriptor heaps and allocate descriptors.
    m_impl->recreateViews();

    // Wait for the fence to finish.
    queue.waitFor(fence);
}

void VulkanFrameBuffer::addImage(const String& name, const RenderTarget& renderTarget, MultiSamplingLevel samples, ResourceUsage usage, ImageDimensions dimensions)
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
        throw RuntimeException("Cannot add image to frame buffer on a released device instance.");

    // Check if there's already another image with the same name.
    auto nameHash = hash(name);

    if (auto match = std::ranges::find_if(m_impl->m_images, [nameHash](auto& image) { return hash(image->name()) == nameHash; }); match != m_impl->m_images.end()) [[unlikely]]
        throw InvalidArgumentException("name", "Another image with the name {0} does already exist within the frame buffer.", name);

    // Add a new image...
    auto index = m_impl->m_images.size();
    auto format = renderTarget.format();
    auto newImage = m_impl->createImage(*device, nameHash, m_impl->m_size, usage, format, samples, dimensions, name);
    m_impl->m_images.push_back(newImage);

    // ... and make sure it is in the right layout.
    auto& queue = device->defaultQueue(QueueType::Graphics);
    auto commandBuffer = queue.createCommandBuffer();
    auto barrier = commandBuffer->makeBarrier(PipelineStage::None, PipelineStage::None);
    barrier->transition(*newImage, ResourceAccess::None, ResourceAccess::None, ImageLayout::Undefined, ImageLayout::Common);
    commandBuffer->barrier(*barrier);
    auto fence = queue.submit(commandBuffer);

    // Re-initialize to reset descriptor heaps and allocate descriptors.
    m_impl->recreateViews();

    // Map the render target to the image.
    this->mapRenderTarget(renderTarget, static_cast<UInt32>(index));

    // Wait for the fence to finish.
    queue.waitFor(fence);
}

SharedPtr<IFrameBufferView> VulkanFrameBuffer::createView(UInt32 firstLayer, UInt32 layers)
{
    // Validate arguments.
    if (firstLayer >= m_impl->m_layers) [[unlikely]]
        throw ArgumentOutOfRangeException("firstLayer", std::make_pair<UInt32>(0u, m_impl->m_layers), firstLayer, "The first layer index was out of range.");

    if (layers != 0u && layers > m_impl->m_layers - firstLayer) [[unlikely]]
        throw ArgumentOutOfRangeException("layers", std::make_pair<UInt32>(0u, m_impl->m_layers - firstLayer), layers, "The number of layers was out of range for the provided first layer.");

    // Check if the device is still valid.
    auto device = m_impl->m_device.lock();

    if (device == nullptr) [[unlikely]]
        throw RuntimeException("Cannot create a frame buffer view on a released device instance.");

    // Create the view instance.
    return m_impl->createView(*device, firstLayer, layers == 0u ? m_impl->m_layers - firstLayer : layers);
}

void VulkanFrameBuffer::resize(const Size2d& renderArea)
{
    this->resizing(this, { renderArea });
    m_impl->resize(renderArea);
    this->resized(this, { renderArea });
}