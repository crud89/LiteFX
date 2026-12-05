#pragma once

#include <litefx/rendering.hpp>

#include "vulkan_api.hpp"
#include "vulkan_formatters.hpp"

#pragma warning(push)
#pragma warning(disable:4250) // Base class members are inherited via dominance.

// NOLINTBEGIN(bugprone-derived-method-shadowing-base-method)

namespace LiteFX::Rendering::Backends {
    using namespace LiteFX::Math;
    using namespace LiteFX::Rendering;

    /// @brief Implements a Vulkan vertex buffer layout.
    ///
    /// @see @ref IVulkanVertexBuffer
    /// @see @ref VulkanIndexBufferLayout
    /// @see @ref VulkanVertexBufferLayoutBuilder
    class LITEFX_VULKAN_API VulkanVertexBufferLayout final : public IVertexBufferLayout {
        LITEFX_IMPLEMENTATION(VulkanVertexBufferLayoutImpl);
        LITEFX_BUILDER(VulkanVertexBufferLayoutBuilder);
        friend struct SharedObject::Allocator<VulkanVertexBufferLayout>;

    private:
        /// @brief Initializes a new vertex buffer layout.
        ///
        /// @param vertexSize The overall size of a single vertex.
        /// @param binding The binding point of the vertex buffers using this layout.
        /// @param inputRate The rate at which the vertex buffer is made available to the vertex shader.
        explicit VulkanVertexBufferLayout(size_t vertexSize, UInt32 binding = 0, VertexBufferInputRate inputRate = VertexBufferInputRate::Vertex);

        /// @brief Initializes a new vertex buffer layout.
        ///
        /// @param vertexSize The overall size of a single vertex.
        /// @param attributes The vertex attributes.
        /// @param binding The binding point of the vertex buffers using this layout.
        /// @param inputRate The rate at which the vertex buffer is made available to the vertex shader.
        explicit VulkanVertexBufferLayout(size_t vertexSize, const Enumerable<BufferAttribute>& attributes, UInt32 binding = 0, VertexBufferInputRate inputRate = VertexBufferInputRate::Vertex);

    private:
        VulkanVertexBufferLayout(VulkanVertexBufferLayout&&) noexcept = delete;
        VulkanVertexBufferLayout(const VulkanVertexBufferLayout&);
        VulkanVertexBufferLayout& operator=(VulkanVertexBufferLayout&&) noexcept = delete;
        VulkanVertexBufferLayout& operator=(const VulkanVertexBufferLayout&) = delete;

    public:
        ~VulkanVertexBufferLayout() noexcept override;

    public:
        /// @brief Creates a new vertex buffer layout.
        ///
        /// @param vertexSize The overall size of a single vertex.
        /// @param binding The binding point of the vertex buffers using this layout.
        /// @param inputRate The rate at which the vertex buffer is made available to the vertex shader.
        /// @return A shared pointer to the newly created vertex buffer layout.
        static inline auto create(size_t vertexSize, UInt32 binding = 0, VertexBufferInputRate inputRate = VertexBufferInputRate::Vertex) {
            return SharedObject::create<VulkanVertexBufferLayout>(vertexSize, binding, inputRate);
        }

        /// @brief Creates a new vertex buffer layout.
        ///
        /// @param vertexSize The overall size of a single vertex.
        /// @param binding The binding point of the vertex buffers using this layout.
        /// @param attributes The vertex attributes.
        /// @param inputRate The rate at which the vertex buffer is made available to the vertex shader.
        /// @return A shared pointer to the newly created vertex buffer layout.
        static inline auto create(size_t vertexSize, const Enumerable<BufferAttribute>& attributes, UInt32 binding = 0, VertexBufferInputRate inputRate = VertexBufferInputRate::Vertex) {
            return SharedObject::create<VulkanVertexBufferLayout>(vertexSize, attributes, binding, inputRate);
        }

        /// @brief Creates a copy of a vertex buffer layout.
        ///
        /// @param other The vertex buffer layout to copy.
        /// @return A shared pointer to the newly created vertex buffer layout.
        static inline auto create(const VulkanVertexBufferLayout& other) {
            return SharedObject::create<VulkanVertexBufferLayout>(other);
        }

        // IVertexBufferLayout interface.
    public:
        /// @copydoc IVertexBufferLayout::attributes
        const Array<BufferAttribute>& attributes() const override;

        /// @copydoc IVertexBufferLayout::inputRate
        VertexBufferInputRate inputRate() const noexcept override;

        // IBufferLayout interface.
    public:
        /// @copydoc IBufferLayout::elementSize
        size_t elementSize() const noexcept override;

        /// @copydoc IBufferLayout::binding
        UInt32 binding() const noexcept override;

        /// @copydoc IBufferLayout::type
        BufferType type() const noexcept override;
    };

    /// @brief Implements a Vulkan index buffer layout.
    ///
    /// @see @ref IVulkanIndexBuffer
    /// @see @ref VulkanVertexBufferLayout
    class LITEFX_VULKAN_API VulkanIndexBufferLayout final : public IIndexBufferLayout {
        LITEFX_IMPLEMENTATION(VulkanIndexBufferLayoutImpl);
        friend struct SharedObject::Allocator<VulkanIndexBufferLayout>;

    private:
        /// @brief Initializes a new index buffer layout
        ///
        /// @param type The type of the indices within the index buffer.
        explicit VulkanIndexBufferLayout(IndexType type);

    private:
        VulkanIndexBufferLayout(VulkanIndexBufferLayout&&) noexcept = delete;
        VulkanIndexBufferLayout(const VulkanIndexBufferLayout&);
        VulkanIndexBufferLayout& operator=(VulkanIndexBufferLayout&&) noexcept = delete;
        VulkanIndexBufferLayout& operator=(const VulkanIndexBufferLayout&) = delete;

    public:
        ~VulkanIndexBufferLayout() noexcept override;

    public:
        /// @brief Creates a new index buffer layout
        ///
        /// @param type The type of the indices within the index buffer.
        /// @return A shared pointer to the newly created index buffer layout instance.
        static inline auto create(IndexType type) {
            return SharedObject::create<VulkanIndexBufferLayout>(type);
        }

        /// @brief Creates a copy of an index buffer layout.
        ///
        /// @param other The index buffer layout to copy.
        /// @return A shared pointer to the newly created index buffer layout instance.
        static inline auto create(const VulkanIndexBufferLayout& other) {
            return SharedObject::create<VulkanIndexBufferLayout>(other);
        }

        // IIndexBufferLayout interface.
    public:
        /// @copydoc IIndexBufferLayout::indexType
        IndexType indexType() const noexcept override;

        // IBufferLayout interface.
    public:
        /// @copydoc IBufferLayout::elementSize
        size_t elementSize() const noexcept override;

        /// @copydoc IBufferLayout::binding
        UInt32 binding() const noexcept override;

        /// @copydoc IBufferLayout::type
        BufferType type() const noexcept override;
    };

    /// @brief Represents the base interface for a Vulkan buffer implementation.
    ///
    /// @see @ref VulkanDescriptorSet
    /// @see @ref IVulkanImage
    /// @see @ref IVulkanVertexBuffer
    /// @see @ref IVulkanIndexBuffer
    class LITEFX_VULKAN_API IVulkanBuffer : public virtual IBuffer, public virtual IResource<VkBuffer> {
    protected:
        IVulkanBuffer() noexcept = default;
        IVulkanBuffer(IVulkanBuffer&&) noexcept = default;
        IVulkanBuffer(const IVulkanBuffer&) = delete;
        IVulkanBuffer& operator=(IVulkanBuffer&&) noexcept = default;
        IVulkanBuffer& operator=(const IVulkanBuffer&) = delete;

    public:
        ~IVulkanBuffer() noexcept override = default;
    };

    /// @brief Represents a Vulkan vertex buffer.
    ///
    /// @see @ref VulkanVertexBufferLayout
    /// @see @ref IVulkanBuffer
    class LITEFX_VULKAN_API IVulkanVertexBuffer : public virtual VertexBuffer<VulkanVertexBufferLayout>, public virtual IVulkanBuffer {
    protected:
        IVulkanVertexBuffer() noexcept = default;
        IVulkanVertexBuffer(IVulkanVertexBuffer&&) noexcept = default;
        IVulkanVertexBuffer(const IVulkanVertexBuffer&) = delete;
        IVulkanVertexBuffer& operator=(IVulkanVertexBuffer&&) noexcept = default;
        IVulkanVertexBuffer& operator=(const IVulkanVertexBuffer&) = delete;

    public:
        ~IVulkanVertexBuffer() noexcept override = default;
    };

    /// @brief Represents a Vulkan index buffer.
    ///
    /// @see @ref VulkanIndexBufferLayout
    /// @see @ref IVulkanBuffer
    class LITEFX_VULKAN_API IVulkanIndexBuffer : public virtual IndexBuffer<VulkanIndexBufferLayout>, public virtual IVulkanBuffer {
    protected:
        IVulkanIndexBuffer() noexcept = default;
        IVulkanIndexBuffer(IVulkanIndexBuffer&&) noexcept = default;
        IVulkanIndexBuffer(const IVulkanIndexBuffer&) = delete;
        IVulkanIndexBuffer& operator=(IVulkanIndexBuffer&&) noexcept = default;
        IVulkanIndexBuffer& operator=(const IVulkanIndexBuffer&) = delete;

    public:
        ~IVulkanIndexBuffer() noexcept override = default;
    };

    /// @brief Represents a Vulkan sampled image or the base interface for a texture.
    ///
    /// @see @ref VulkanDescriptorLayout
    /// @see @ref VulkanDescriptorSet
    /// @see @ref VulkanDescriptorSetLayout
    /// @see @ref IVulkanBuffer
    /// @see @ref IVulkanSampler
    class LITEFX_VULKAN_API IVulkanImage : public virtual IImage, public virtual IResource<VkImage> {
    protected:
        IVulkanImage() noexcept = default;
        IVulkanImage(IVulkanImage&&) noexcept = default;
        IVulkanImage(const IVulkanImage&) = delete;
        IVulkanImage& operator=(IVulkanImage&&) noexcept = default;
        IVulkanImage& operator=(const IVulkanImage&) = delete;

    public:
        ~IVulkanImage() noexcept override = default;

    public:
        /// @brief Returns the image resource aspect mask for all sub-resources.
        ///
        /// @return The image resource aspect mask.
        virtual VkImageAspectFlags aspectMask() const noexcept = 0;

        /// @brief Returns the image resource aspect mask for a single sub-resource.
        ///
        /// @param plane The sub-resource identifier to query the aspect mask from.
        /// @return The image resource aspect mask.
        virtual VkImageAspectFlags aspectMask(UInt32 plane) const = 0;
    };

    /// @brief Represents a Vulkan sampler.
    ///
    /// @see @ref VulkanDescriptorLayout
    /// @see @ref VulkanDescriptorSet
    /// @see @ref VulkanDescriptorSetLayout
    /// @see @ref IVulkanImage
    class LITEFX_VULKAN_API IVulkanSampler : public virtual ISampler, public virtual IResource<VkSampler> {
    protected:
        IVulkanSampler() noexcept = default;
        IVulkanSampler(IVulkanSampler&&) noexcept = default;
        IVulkanSampler(const IVulkanSampler&) = delete;
        IVulkanSampler& operator=(IVulkanSampler&&) noexcept = default;
        IVulkanSampler& operator=(const IVulkanSampler&) = delete;

    public:
        ~IVulkanSampler() noexcept override = default;

    public:
        /// @brief Returns a reference to the sampler create info structure which was used to create the sampler.
        /// 
        /// @return A reference to the sampler's create info structure.
        virtual const VkSamplerCreateInfo& createInfo() const noexcept = 0;
    };

    /// @brief Represents the base interface for a Vulkan acceleration structure implementation.
    ///
    /// @see @ref VulkanDescriptorSet
    /// @see @ref VulkanBottomLevelAccelerationStructure
    /// @see @ref VulkanTopLevelAccelerationStructure
    class LITEFX_VULKAN_API IVulkanAccelerationStructure : public virtual IAccelerationStructure, public virtual IResource<VkAccelerationStructureKHR> {
    protected:
        IVulkanAccelerationStructure() noexcept = default;
        IVulkanAccelerationStructure(IVulkanAccelerationStructure&&) noexcept = default;
        IVulkanAccelerationStructure(const IVulkanAccelerationStructure&) = delete;
        IVulkanAccelerationStructure& operator=(IVulkanAccelerationStructure&&) noexcept = default;
        IVulkanAccelerationStructure& operator=(const IVulkanAccelerationStructure&) = delete;

    public:
        ~IVulkanAccelerationStructure() noexcept override = default;
    };

    /// @brief Implements a Vulkan bottom-level acceleration structure (BLAS).
    ///
    /// @see @ref VulkanTopLevelAccelerationStructure
    class LITEFX_VULKAN_API VulkanBottomLevelAccelerationStructure final : public IBottomLevelAccelerationStructure, public virtual IVulkanAccelerationStructure, public virtual StateResource, public virtual Resource<VkAccelerationStructureKHR> {
        LITEFX_IMPLEMENTATION(VulkanBottomLevelAccelerationStructureImpl);
        friend class VulkanDevice;
        friend class VulkanCommandBuffer;

        using IAccelerationStructure::build;
        using IAccelerationStructure::update;
        using IBottomLevelAccelerationStructure::copy;

    public:
        /// @brief Initializes a new Vulkan bottom-level acceleration structure (BLAS).
        ///
        /// @param flags The flags that define how the acceleration structure is built.
        /// @param name The name of the acceleration structure resource.
        /// @throws InvalidArgumentException Thrown if the provided @p flags contain an unsupported combination of flags.
        /// @see @ref AccelerationStructureFlags
        explicit VulkanBottomLevelAccelerationStructure(AccelerationStructureFlags flags = AccelerationStructureFlags::None, StringView name = "");

        VulkanBottomLevelAccelerationStructure(VulkanBottomLevelAccelerationStructure&&) noexcept;
        VulkanBottomLevelAccelerationStructure(const VulkanBottomLevelAccelerationStructure&) = delete;
        VulkanBottomLevelAccelerationStructure& operator=(VulkanBottomLevelAccelerationStructure&&) noexcept;
        VulkanBottomLevelAccelerationStructure& operator=(const VulkanBottomLevelAccelerationStructure&) = delete;
        ~VulkanBottomLevelAccelerationStructure() noexcept override;

        // IAccelerationStructure interface.
    public:
        /// @copydoc IAccelerationStructure::flags
        AccelerationStructureFlags flags() const noexcept override;

        /// @copydoc IAccelerationStructure::buffer
        SharedPtr<const IVulkanBuffer> buffer() const noexcept;

        /// @copydoc IAccelerationStructure::build
        void build(const VulkanCommandBuffer& commandBuffer, const SharedPtr<const IVulkanBuffer>& scratchBuffer = nullptr, const SharedPtr<const IVulkanBuffer>& buffer = nullptr, UInt64 offset = 0, UInt64 maxSize = 0);

        /// @copydoc IAccelerationStructure::update
        void update(const VulkanCommandBuffer& commandBuffer, const SharedPtr<const IVulkanBuffer>& scratchBuffer = nullptr, const SharedPtr<const IVulkanBuffer>& buffer = nullptr, UInt64 offset = 0, UInt64 maxSize = 0);

        /// @copydoc IBottomLevelAccelerationStructure::copy
        void copy(const VulkanCommandBuffer& commandBuffer, VulkanBottomLevelAccelerationStructure& destination, bool compress = false, const SharedPtr<const IVulkanBuffer>& buffer = nullptr, UInt64 offset = 0, bool copyBuildInfo = true) const;

        /// @copydoc IAccelerationStructure::offset
        UInt64 offset() const noexcept override;

        /// @copydoc IAccelerationStructure::size
        UInt64 size() const noexcept override;

        // IBottomLevelAccelerationStructure interface.
    public:
        /// @copydoc IBottomLevelAccelerationStructure::triangleMeshes
        const Array<TriangleMesh>& triangleMeshes() const noexcept override;

        /// @copydoc IBottomLevelAccelerationStructure::addTriangleMesh(const TriangleMesh&)
        void addTriangleMesh(const TriangleMesh& mesh) override;

        /// @copydoc IBottomLevelAccelerationStructure::boundingBoxes
        const Array<BoundingBoxes>& boundingBoxes() const noexcept override;

        /// @copydoc IBottomLevelAccelerationStructure::addBoundingBox(const BoundingBoxes&)
        void addBoundingBox(const BoundingBoxes& aabb) override;

        /// @copydoc IBottomLevelAccelerationStructure::clear
        void clear() noexcept override;

        /// @copydoc IBottomLevelAccelerationStructure::remove(const TriangleMesh&)
        bool remove(const TriangleMesh& mesh) noexcept override;

        /// @copydoc IBottomLevelAccelerationStructure::remove(const BoundingBoxes&)
        bool remove(const BoundingBoxes& aabb) noexcept override;

    private:
        Array<std::pair<UInt32, VkAccelerationStructureGeometryKHR>> buildInfo() const;
        void updateState(const VulkanDevice* device, VkAccelerationStructureKHR handle) noexcept;

    private:
        SharedPtr<const IBuffer> getBuffer() const noexcept override;
        void doBuild(const ICommandBuffer& commandBuffer, const SharedPtr<const IBuffer>& scratchBuffer, const SharedPtr<const IBuffer>& buffer, UInt64 offset, UInt64 maxSize) override;
        void doUpdate(const ICommandBuffer& commandBuffer, const SharedPtr<const IBuffer>& scratchBuffer, const SharedPtr<const IBuffer>& buffer, UInt64 offset, UInt64 maxSize) override;
        void doCopy(const ICommandBuffer& commandBuffer, IBottomLevelAccelerationStructure& destination, bool compress, const SharedPtr<const IBuffer>& buffer, UInt64 offset, bool copyBuildInfo) const override;
    };

    /// @brief Implements a Vulkan top-level acceleration structure (TLAS).
    ///
    /// @see @ref VulkanBottomLevelAccelerationStructure
    class LITEFX_VULKAN_API VulkanTopLevelAccelerationStructure final : public ITopLevelAccelerationStructure, public virtual IVulkanAccelerationStructure, public virtual StateResource, public virtual Resource<VkAccelerationStructureKHR> {
        LITEFX_IMPLEMENTATION(VulkanTopLevelAccelerationStructureImpl);
        friend class VulkanDevice;
        friend class VulkanCommandBuffer;

        using IAccelerationStructure::build;
        using IAccelerationStructure::update;
        using ITopLevelAccelerationStructure::copy;

    public:
        /// @brief Initializes a new Vulkan top-level acceleration structure (BLAS).
        ///
        /// @param flags The flags that define how the acceleration structure is built.
        /// @param name The name of the acceleration structure resource.
        /// @throws InvalidArgumentException Thrown if the provided @p flags contain an unsupported combination of flags.
        /// @see @ref AccelerationStructureFlags
        explicit VulkanTopLevelAccelerationStructure(AccelerationStructureFlags flags = AccelerationStructureFlags::None, StringView name = "");

        VulkanTopLevelAccelerationStructure(VulkanTopLevelAccelerationStructure&&) noexcept;
        VulkanTopLevelAccelerationStructure(const VulkanTopLevelAccelerationStructure&) = delete;
        VulkanTopLevelAccelerationStructure& operator=(VulkanTopLevelAccelerationStructure&&) noexcept;
        VulkanTopLevelAccelerationStructure& operator=(const VulkanTopLevelAccelerationStructure&) = delete;
        ~VulkanTopLevelAccelerationStructure() noexcept override;

        // IAccelerationStructure interface.
    public:
        /// @copydoc IAccelerationStructure::flags
        AccelerationStructureFlags flags() const noexcept override;

        /// @copydoc IAccelerationStructure::buffer
        SharedPtr<const IVulkanBuffer> buffer() const noexcept;

        /// @copydoc IAccelerationStructure::build
        void build(const VulkanCommandBuffer& commandBuffer, const SharedPtr<const IVulkanBuffer>& scratchBuffer = nullptr, const SharedPtr<const IVulkanBuffer>& buffer = nullptr, UInt64 offset = 0, UInt64 maxSize = 0);

        /// @copydoc IAccelerationStructure::update
        void update(const VulkanCommandBuffer& commandBuffer, const SharedPtr<const IVulkanBuffer>& scratchBuffer = nullptr, const SharedPtr<const IVulkanBuffer>& buffer = nullptr, UInt64 offset = 0, UInt64 maxSize = 0);

        /// @copydoc ITopLevelAccelerationStructure::copy
        void copy(const VulkanCommandBuffer& commandBuffer, VulkanTopLevelAccelerationStructure& destination, bool compress = false, const SharedPtr<const IVulkanBuffer>& buffer = nullptr, UInt64 offset = 0, bool copyBuildInfo = true) const;

        /// @copydoc IAccelerationStructure::offset
        UInt64 offset() const noexcept override;

        /// @copydoc IAccelerationStructure::size
        UInt64 size() const noexcept override;

        // ITopLevelAccelerationStructure interface.
    public:
        /// @copydoc ITopLevelAccelerationStructure::instances
        const Array<Instance>& instances() const noexcept override;

        /// @copydoc ITopLevelAccelerationStructure::addInstance(const Instance&)
        void addInstance(const Instance& instance) override;

        /// @copydoc ITopLevelAccelerationStructure::clear
        void clear() noexcept override;

        /// @copydoc ITopLevelAccelerationStructure::remove
        bool remove(const Instance& mesh) noexcept override;

    private:
        Array<VkAccelerationStructureInstanceKHR> buildInfo() const;
        void updateState(const VulkanDevice* device, VkAccelerationStructureKHR handle) noexcept;

    private:
        SharedPtr<const IBuffer> getBuffer() const noexcept override;
        void doBuild(const ICommandBuffer& commandBuffer, const SharedPtr<const IBuffer>& scratchBuffer, const SharedPtr<const IBuffer>& buffer, UInt64 offset, UInt64 maxSize) override;
        void doUpdate(const ICommandBuffer& commandBuffer, const SharedPtr<const IBuffer>& scratchBuffer, const SharedPtr<const IBuffer>& buffer, UInt64 offset, UInt64 maxSize) override;
        void doCopy(const ICommandBuffer& commandBuffer, ITopLevelAccelerationStructure& destination, bool compress, const SharedPtr<const IBuffer>& buffer, UInt64 offset, bool copyBuildInfo) const override;
    };

    /// @brief Implements a Vulkan resource barrier.
    ///
    /// @see @ref VulkanCommandBuffer
    /// @see @ref IVulkanBuffer
    /// @see @ref IVulkanImage
    /// @see @ref Barrier
    class LITEFX_VULKAN_API VulkanBarrier final : public Barrier<IVulkanBuffer, IVulkanImage> {
        LITEFX_IMPLEMENTATION(VulkanBarrierImpl);
        LITEFX_BUILDER(VulkanBarrierBuilder);

    public:
        using base_type = Barrier<IVulkanBuffer, IVulkanImage>;
        using base_type::transition;

    public:
        /// @brief Initializes a new Vulkan barrier.
        ///
        /// @param syncBefore The pipeline stage(s) all previous commands have to finish before the barrier is executed.
        /// @param syncAfter The pipeline stage(s) all subsequent commands are blocked at until the barrier is executed.
        explicit VulkanBarrier(PipelineStage syncBefore, PipelineStage syncAfter) noexcept;

        VulkanBarrier(VulkanBarrier&&) noexcept;
        VulkanBarrier(const VulkanBarrier&);
        VulkanBarrier& operator=(VulkanBarrier&&) noexcept;
        VulkanBarrier& operator=(const VulkanBarrier&);
        ~VulkanBarrier() noexcept override;

    private:
        explicit VulkanBarrier() noexcept;
        PipelineStage& syncBefore() noexcept;
        PipelineStage& syncAfter() noexcept;

        // Barrier interface.
    public:
        /// @copydoc IBarrier::syncBefore
        PipelineStage syncBefore() const noexcept override;

        /// @copydoc IBarrier::syncAfter
        PipelineStage syncAfter() const noexcept override;

        /// @copydoc IBarrier::wait
        void wait(ResourceAccess accessBefore, ResourceAccess accessAfter) override;

        /// @copydoc Barrier::transition(const buffer_type&, ResourceAccess, ResourceAccess)
        void transition(const IVulkanBuffer& buffer, ResourceAccess accessBefore, ResourceAccess accessAfter) override;

        /// @copydoc Barrier::transition(const buffer_type&, UInt32, ResourceAccess, ResourceAccess)
        void transition(const IVulkanBuffer& buffer, UInt32 element, ResourceAccess accessBefore, ResourceAccess accessAfter) override;

        /// @copydoc Barrier::transition(const image_type&, ResourceAccess, ResourceAccess, ImageLayout)
        void transition(const IVulkanImage& image, ResourceAccess accessBefore, ResourceAccess accessAfter, ImageLayout toLayout) override {
            this->transition(image, accessBefore, accessAfter, ImageLayout::Common, toLayout);
        }

        /// @copydoc Barrier::transition(const image_type&, ResourceAccess, ResourceAccess, ImageLayout, ImageLayout)
        void transition(const IVulkanImage& image, ResourceAccess accessBefore, ResourceAccess accessAfter, ImageLayout fromLayout, ImageLayout toLayout) override;

        /// @copydoc Barrier::transition(const image_type&, UInt32, UInt32, UInt32, UInt32, UInt32, ResourceAccess, ResourceAccess, ImageLayout)
        void transition(const IVulkanImage& image, UInt32 level, UInt32 levels, UInt32 layer, UInt32 layers, UInt32 plane, ResourceAccess accessBefore, ResourceAccess accessAfter, ImageLayout toLayout) override {
            this->transition(image, level, levels, layer, layers, plane, accessBefore, accessAfter, ImageLayout::Common, toLayout);
        }

        /// @copydoc Barrier::transition(const image_type&, UInt32, UInt32, UInt32, UInt32, UInt32, ResourceAccess, ResourceAccess, ImageLayout, ImageLayout)
        void transition(const IVulkanImage& image, UInt32 level, UInt32 levels, UInt32 layer, UInt32 layers, UInt32 plane, ResourceAccess accessBefore, ResourceAccess accessAfter, ImageLayout fromLayout, ImageLayout toLayout) override;

    public:
        /// @brief Adds the barrier to a command buffer and updates the resource target states.
        ///
        /// @param commandBuffer The command buffer to add the barriers to.
        /// @throws RuntimeException Thrown, if any of the contained barriers is a image barrier that targets a sub-resource range that does not share the same @ref ImageLayout in all sub-resources.
        void execute(const VulkanCommandBuffer& commandBuffer) const;
    };

    /// @brief Implements a Vulkan @ref IShaderModule.
    ///
    /// @see @ref VulkanShaderProgram
    /// @see @ref VulkanDevice
    /// @see https://github.com/crud89/LiteFX/wiki/Shader-Development
    class LITEFX_VULKAN_API VulkanShaderModule final : public IShaderModule, public Resource<VkShaderModule> {
        LITEFX_IMPLEMENTATION(VulkanShaderModuleImpl);

    public:
        /// @brief Initializes a new Vulkan shader module.
        ///
        /// @param device The parent device, this shader module has been created from.
        /// @param type The shader stage, this module is used in.
        /// @param fileName The file name of the module source.
        /// @param entryPoint The name of the module entry point.
        /// @param shaderLocalDescriptor The descriptor that binds shader-local data for ray-tracing shaders.
        explicit VulkanShaderModule(const VulkanDevice& device, ShaderStage type, const String& fileName, const String& entryPoint = "main", const Optional<DescriptorBindingPoint>& shaderLocalDescriptor = std::nullopt);

        /// @brief Initializes a new Vulkan shader module.
        ///
        /// @param device The parent device, this shader module has been created from.
        /// @param type The shader stage, this module is used in.
        /// @param stream The file stream of the module source.
        /// @param name The file name of the module source.
        /// @param entryPoint The name of the module entry point.
        /// @param shaderLocalDescriptor The descriptor that binds shader-local data for ray-tracing shaders.
        explicit VulkanShaderModule(const VulkanDevice& device, ShaderStage type, std::istream& stream, const String& name, const String& entryPoint = "main", const Optional<DescriptorBindingPoint>& shaderLocalDescriptor = std::nullopt);

        VulkanShaderModule(VulkanShaderModule&&) noexcept;
        VulkanShaderModule(const VulkanShaderModule&) = delete;
        VulkanShaderModule& operator=(VulkanShaderModule&&) noexcept;
        VulkanShaderModule& operator=(const VulkanShaderModule&) = delete;
        ~VulkanShaderModule() noexcept override;

        // ShaderModule interface.
    public:
        /// @copydoc IShaderModule::fileName
        const String& fileName() const noexcept override;

        /// @copydoc IShaderModule::entryPoint
        const String& entryPoint() const noexcept override;

        /// @copydoc IShaderModule::type
        ShaderStage type() const noexcept override;

        /// @copydoc IShaderModule::shaderLocalDescriptor
        const Optional<DescriptorBindingPoint>& shaderLocalDescriptor() const noexcept override;

    public:
        /// @brief Returns the shader byte code.
        ///
        /// @return The shader byte code.
        const Array<UInt32>& bytecode() const noexcept;

        /// @brief Returns the shader stage creation info for convenience.
        ///
        /// @param pNext The extension chain added to the pipeline shader stage creation info.
        /// @return The shader stage creation info for convenience.
        VkPipelineShaderStageCreateInfo shaderStageDefinition(const void* pNext = nullptr) const;
    };

    /// @brief Implements a Vulkan @ref ShaderProgram.
    ///
    /// @see @ref VulkanShaderProgramBuilder
    /// @see @ref VulkanShaderModule
    /// @see https://github.com/crud89/LiteFX/wiki/Shader-Development
    class LITEFX_VULKAN_API VulkanShaderProgram final : public ShaderProgram<VulkanShaderModule> {
        LITEFX_IMPLEMENTATION(VulkanShaderProgramImpl);
        LITEFX_BUILDER(VulkanShaderProgramBuilder);
        friend struct SharedObject::Allocator<VulkanShaderProgram>;

    private:
        /// @brief Initializes a new Vulkan shader program.
        ///
        /// @param device The parent device of the shader program.
        /// @param modules The shader modules used by the shader program.
        explicit VulkanShaderProgram(const VulkanDevice& device, Enumerable<UniquePtr<VulkanShaderModule>>&& modules);

        /// @brief Initializes a new Vulkan shader program.
        ///
        /// @param device The parent device of the shader program.
        explicit VulkanShaderProgram(const VulkanDevice& device);

    public:
        VulkanShaderProgram(VulkanShaderProgram&&) noexcept = delete;
        VulkanShaderProgram(const VulkanShaderProgram&) = delete;
        VulkanShaderProgram& operator=(VulkanShaderProgram&&) noexcept = delete;
        VulkanShaderProgram& operator=(const VulkanShaderProgram&) = delete;

    public:
        ~VulkanShaderProgram() noexcept override;

        // Factory method.
    public:
        /// @brief Creates a new Vulkan shader program.
        ///
        /// @param device The parent device of the shader program.
        /// @param modules The shader modules used by the shader program.
        /// @return A shared pointer to the newly created shader program instance.
        static inline auto create(const VulkanDevice& device, Enumerable<UniquePtr<VulkanShaderModule>>&& modules) {
            return SharedObject::create<VulkanShaderProgram>(device, std::move(modules));
        }

    private:
        /// @brief Creates a new Vulkan shader program.
        ///
        /// @return A shared pointer to the newly created shader program instance.
        static inline auto create(const VulkanDevice& device) {
            return SharedObject::create<VulkanShaderProgram>(device);
        }

    public:
        /// @copydoc ShaderProgram::modules
        const Array<UniquePtr<const VulkanShaderModule>>& modules() const noexcept override;

        /// @copydoc IShaderProgram::reflectPipelineLayout
        SharedPtr<VulkanPipelineLayout> reflectPipelineLayout(Enumerable<PipelineBindingHint> hints = {}) const;

    private:
        SharedPtr<IPipelineLayout> parsePipelineLayout(Enumerable<PipelineBindingHint> hints) const override {
            return std::static_pointer_cast<IPipelineLayout>(this->reflectPipelineLayout(hints));
        }
    };

    /// @brief Implements a Vulkan @ref DescriptorSet.
    ///
    /// @see @ref VulkanDescriptorSetLayout
    class LITEFX_VULKAN_API VulkanDescriptorSet final : public DescriptorSet<IVulkanBuffer, IVulkanImage, IVulkanSampler, IVulkanAccelerationStructure> {
        LITEFX_IMPLEMENTATION(VulkanDescriptorSetImpl);
        friend class VulkanDescriptorSetLayout;

    public:
        using base_type = DescriptorSet<IVulkanBuffer, IVulkanImage, IVulkanSampler, IVulkanAccelerationStructure>;
        using IDescriptorSet::update;

    private:
        /// @brief Initializes the descriptor set from a cached buffer. This is only called from the descriptor set layout.
        ///
        /// @param layout The parent layout of the descriptor set.
        /// @param resourceHeap The host-local resource descriptor heap to take over.
        /// @param samplerHeap The host-local sampler descriptor heap to take over.
        explicit VulkanDescriptorSet(const VulkanDescriptorSetLayout& layout, Array<Byte>&& resourceHeap, Array<Byte>&& samplerHeap);

    public:
        /// @brief Initializes a new descriptor set.
        ///
        /// @param layout The parent descriptor set layout.
        /// @param unboundedArraySize The size of the unbounded runtime array, if available.
        explicit VulkanDescriptorSet(const VulkanDescriptorSetLayout& layout, UInt32 unboundedArraySize = std::numeric_limits<UInt32>::max());

        VulkanDescriptorSet(VulkanDescriptorSet&&) noexcept = delete;
        VulkanDescriptorSet(const VulkanDescriptorSet&) = delete;
        VulkanDescriptorSet& operator=(VulkanDescriptorSet&&) noexcept = delete;
        VulkanDescriptorSet& operator=(const VulkanDescriptorSet&) = delete;
        ~VulkanDescriptorSet() noexcept override;

    public:
        /// @brief Returns the parent descriptor set layout.
        ///
        /// @return The parent descriptor set layout.
        const VulkanDescriptorSetLayout& layout() const noexcept;

    private:
        /// @brief Releases the underlying buffer of the descriptor set's local heap and returns it to the caller (usually the parent descriptor set layout).
        ///
        /// @param heapType The type of the host-local descriptor heap to release.
        /// @return The underlying descriptor heap buffer.
        Array<Byte>&& releaseBuffer(DescriptorHeapType heapType) const;

    public:
        /// @brief Returns a view over the underlying descriptor heap buffer.
        ///
        /// @param heapType The type of the descriptor heap for which to obtain the descriptor heap buffer.
        /// @return A view over the underlying heap descriptor buffer.
        Span<const Byte> descriptorBuffer(DescriptorHeapType heapType) const;

    public:
        /// @copydoc IDescriptorSet::capacity
        UInt32 capacity(UInt32 binding) const noexcept override;

        /// @copydoc IDescriptorSet::globalHeapAllocation
        DescriptorHeapAllocation globalHeapAllocation(DescriptorHeapType heapType) const override;

    private:
        void updateBinding(UInt32 index, const DescriptorBinding& binding) const override;
    };

    /// @brief Implements a Vulkan @ref IDescriptorRange.
    class LITEFX_VULKAN_API VulkanDescriptorRange final : public IDescriptorRange {
        LITEFX_IMPLEMENTATION(VulkanDescriptorRangeImpl);

    public:
        friend class VulkanDevice;
        using IDescriptorRange::update;

    private:
        /// @brief Creates a new descriptor range instance.
        /// 
        /// @param device The device from which descriptor range is allocated.
        /// @param allocation The allocation of the descriptors.
        explicit VulkanDescriptorRange(const VulkanDevice& device, DescriptorHeapAllocation&& allocation);

    public:
        VulkanDescriptorRange(const VulkanDescriptorRange&) = delete;
        VulkanDescriptorRange(VulkanDescriptorRange&&) noexcept = default;
        VulkanDescriptorRange& operator=(const VulkanDescriptorRange&) = delete;
        VulkanDescriptorRange& operator=(VulkanDescriptorRange&&) noexcept = default;

        ~VulkanDescriptorRange() override = default;

    public:
        /// @copydoc IDescriptorRange::heap
        DescriptorHeapType heap() const noexcept override;

        /// @copydoc IDescriptorRange::size
        UInt32 size() const noexcept override;

        /// @copydoc IDescriptorRange::globalIndex
        UInt32 globalIndex(UInt32 element = 0) const override;

    private:
        void updateBinding(DescriptorType type, DescriptorImageLayout imageLayout, UInt32 index, const DescriptorBinding& binding) const override;
    };

    /// @brief Implements a Vulkan @ref IDescriptorLayout
    ///
    /// @see @ref IVulkanBuffer
    /// @see @ref IVulkanImage
    /// @see @ref IVulkanSampler
    /// @see @ref VulkanDescriptorSet
    /// @see @ref VulkanDescriptorSetLayout
    class LITEFX_VULKAN_API VulkanDescriptorLayout final : public IDescriptorLayout {
        LITEFX_IMPLEMENTATION(VulkanDescriptorLayoutImpl);

    public:
        /// @brief Initializes a new Vulkan descriptor layout.
        /// 
        /// If @p type refers to an image descriptor, the image layout will be set to @ref DescriptorImageLayout::Texture2D. For all other types, it will be set to @ref DescriptorImageLayout::None.
        ///
        /// @param type The type of the descriptor.
        /// @param binding The binding point for the descriptor.
        /// @param elementSize The size of the descriptor.
        /// @param descriptors The number of descriptors in the descriptor array. If @p unbounded is set, this value sets the upper limit for the array size.
        /// @param unbounded If set to `true`, the descriptor will be defined as a runtime-allocated, unbounded array.
        /// @param local Determines if the descriptor is part of the local or global root signature for ray-tracing shaders.
        /// @see @ref descriptors
        VulkanDescriptorLayout(DescriptorType type, UInt32 binding, size_t elementSize, UInt32 descriptors = 1, bool unbounded = false, bool local = false);

        /// @brief Initializes a new Vulkan descriptor layout.
        ///
        /// @param type The type of the descriptor.
        /// @param binding The binding point for the descriptor.
        /// @param elementSize The size of the descriptor.
        /// @param imageLayout The layout of an image descriptor.
        /// @param descriptors The number of descriptors in the descriptor array. If @p unbounded is set, this value sets the upper limit for the array size.
        /// @param unbounded If set to `true`, the descriptor will be defined as a runtime-allocated, unbounded array.
        /// @param local Determines if the descriptor is part of the local or global root signature for ray-tracing shaders.
        /// @see @ref descriptors
        VulkanDescriptorLayout(DescriptorType type, UInt32 binding, size_t elementSize, DescriptorImageLayout imageLayout, UInt32 descriptors = 1, bool unbounded = false, bool local = false);

        /// @brief Initializes a new Vulkan descriptor layout for a static sampler.
        ///
        /// @param staticSampler The static sampler to initialize the state with.
        /// @param binding The binding point for the descriptor.
        /// @param local Determines if the descriptor is part of the local or global root signature for ray-tracing shaders.
        VulkanDescriptorLayout(const IVulkanSampler& staticSampler, UInt32 binding, bool local = false);

        /// @brief Initializes a new Vulkan descriptor layout for an input attachment.
        ///
        /// @param binding The binding point for the descriptor.
        /// @param inputAttachmentIndex The index of the input attachment.
        /// @param imageLayout The image layout of the input attachment, i.e., how the shader accesses it. Must be @ref DescriptorImageLayout::Texture2D or @ref DescriptorImageLayout::Texture2DArray.
        VulkanDescriptorLayout(UInt32 binding, UInt32 inputAttachmentIndex, DescriptorImageLayout imageLayout = DescriptorImageLayout::Texture2D);

        VulkanDescriptorLayout(VulkanDescriptorLayout&&) noexcept;
        VulkanDescriptorLayout(const VulkanDescriptorLayout&);
        VulkanDescriptorLayout& operator=(VulkanDescriptorLayout&&) noexcept;
        VulkanDescriptorLayout& operator=(const VulkanDescriptorLayout&);
        ~VulkanDescriptorLayout() noexcept override;

        // IDescriptorLayout interface.
    public:
        /// @copydoc IDescriptorLayout::descriptorType
        DescriptorType descriptorType() const noexcept override;

        /// @copydoc IDescriptorLayout::imageLayout
        DescriptorImageLayout imageLayout() const noexcept override;

        /// @copydoc IDescriptorLayout::descriptors
        UInt32 descriptors() const noexcept override;

        /// @copydoc IDescriptorLayout::unbounded
        bool unbounded() const noexcept override;

        /// @copydoc IDescriptorLayout::staticSampler
        const IVulkanSampler* staticSampler() const noexcept override;

        /// @copydoc IDescriptorLayout::local 
        bool local() const noexcept override;

        // IBufferLayout interface.
    public:
        /// @copydoc IBufferLayout::elementSize
        size_t elementSize() const noexcept override;

        /// @copydoc IBufferLayout::binding
        UInt32 binding() const noexcept override;

        /// @copydoc IBufferLayout::type
        BufferType type() const noexcept override;

        // VulkanDescriptorLayout
    public:
        /// @brief The index of the input attachment mapped to this descriptor.
        ///
        /// If @ref descriptorType returns @ref DescriptorType::InputAttachment this value refers to the index of the input attachment within a set of input attachments of a @ref VulkanRenderPass. Otherwise, the
        /// value is ignored.
        ///
        /// @return The index of the input attachment mapped to this descriptor.
        UInt32 inputAttachmentIndex() const noexcept;
    };

    /// @brief Implements a Vulkan @ref DescriptorSetLayout.
    ///
    /// @see @ref VulkanDescriptorSet
    /// @see @ref VulkanDescriptorSetLayoutBuilder
    class LITEFX_VULKAN_API VulkanDescriptorSetLayout final : public DescriptorSetLayout<VulkanDescriptorLayout, VulkanDescriptorSet> {
        LITEFX_IMPLEMENTATION(VulkanDescriptorSetLayoutImpl);
        LITEFX_BUILDER(VulkanDescriptorSetLayoutBuilder);
        friend struct SharedObject::Allocator<VulkanDescriptorSetLayout>;

    public:
        using base_type = DescriptorSetLayout<VulkanDescriptorLayout, VulkanDescriptorSet>;
        using base_type::free;
        using base_type::allocate;

    private:
        /// @brief Initializes a Vulkan descriptor set layout.
        ///
        /// @param device The parent device, the pipeline layout has been created from.
        /// @param descriptorLayouts The descriptor layouts of the descriptors within the descriptor set.
        /// @param space The space or set id of the descriptor set.
        /// @param stages The shader stages, the descriptor sets are bound to.
        explicit VulkanDescriptorSetLayout(const VulkanDevice& device, const Enumerable<VulkanDescriptorLayout>& descriptorLayouts, UInt32 space, ShaderStage stages);
        
        /// @brief Initializes a Vulkan descriptor set layout.
        ///
        /// @param device The parent device, the pipeline layout has been created from.
        explicit VulkanDescriptorSetLayout(const VulkanDevice& device);

    private:
        VulkanDescriptorSetLayout(VulkanDescriptorSetLayout&&) noexcept = delete;
        VulkanDescriptorSetLayout(const VulkanDescriptorSetLayout& other);
        VulkanDescriptorSetLayout& operator=(VulkanDescriptorSetLayout&&) noexcept = delete;
        VulkanDescriptorSetLayout& operator=(const VulkanDescriptorSetLayout&) = delete;

    public:
        ~VulkanDescriptorSetLayout() noexcept override = default;

    public:
        /// @brief Creates a Vulkan descriptor set layout.
        ///
        /// @param device The device, the descriptor set layout is created on.
        /// @param descriptorLayouts The descriptor layouts of the descriptors within the descriptor set.
        /// @param space The space or set id of the descriptor set.
        /// @param stages The shader stages, the descriptor sets are bound to.
        /// @return Returns a shared pointer to the newly created descriptor set layout.
        static inline auto create(const VulkanDevice& device, const Enumerable<VulkanDescriptorLayout>& descriptorLayouts, UInt32 space, ShaderStage stages) {
            return SharedObject::create<VulkanDescriptorSetLayout>(device, descriptorLayouts, space, stages);
        }

        /// @brief Creates a copy of a Vulkan descriptor set layout.
        ///
        /// @param other The descriptor set layout to copy.
        /// @return Returns a shared pointer to the newly created descriptor set layout.
        static inline auto create(const VulkanDescriptorSetLayout& other) {
            return SharedObject::create<VulkanDescriptorSetLayout>(other);
        }

    private:
        /// @brief Creates a Vulkan descriptor set layout.
        ///
        /// @param device The device, the descriptor set layout is created on.
        /// @return Returns a shared pointer to the newly created descriptor set layout.
        static inline auto create(const VulkanDevice& device) {
            return SharedObject::create<VulkanDescriptorSetLayout>(device);
        }

    public:
        /// @brief Returns a reference of the device, the pipeline layout has been created from.
        ///
        /// @return A reference of the device, the pipeline layout has been created from.
        const VulkanDevice& device() const noexcept;

        /// @brief Returns the maximum allowed size for an unbounded array in a descriptor set created with this layout, or `0` if the layout does not contain an unbounded array.
        ///
        /// @return The maximum allowed size for an unbounded array in a descriptor set created with this layout
        UInt32 maxUnboundedArraySize() const noexcept;

    public:
        /// @copydoc DescriptorSetLayout::descriptors
        const Array<VulkanDescriptorLayout>& descriptors() const noexcept override;

        /// @copydoc DescriptorSetLayout::descriptor
        const VulkanDescriptorLayout& descriptor(UInt32 binding) const override;

        /// @copydoc IDescriptorSetLayout::allocationLayout 
        const DescriptorAllocationLayout& allocationLayout() const noexcept override;

        /// @copydoc IDescriptorSetLayout::space
        UInt32 space() const noexcept override;

        /// @copydoc IDescriptorSetLayout::shaderStages
        ShaderStage shaderStages() const noexcept override;

        /// @copydoc IDescriptorSetLayout::uniforms
        UInt32 uniforms() const noexcept override;

        /// @copydoc IDescriptorSetLayout::storages
        UInt32 storages() const noexcept override;

        /// @copydoc IDescriptorSetLayout::images
        UInt32 images() const noexcept override;

        /// @copydoc IDescriptorSetLayout::buffers
        UInt32 buffers() const noexcept override;

        /// @copydoc IDescriptorSetLayout::samplers
        UInt32 samplers() const noexcept override;

        /// @copydoc IDescriptorSetLayout::staticSamplers
        UInt32 staticSamplers() const noexcept override;

        /// @copydoc IDescriptorSetLayout::inputAttachments
        UInt32 inputAttachments() const noexcept override;

        /// @copydoc IDescriptorSetLayout::containsUnboundedArray
        bool containsUnboundedArray() const noexcept override;

        /// @copydoc IDescriptorSetLayout::getDescriptorOffset
        UInt32 getDescriptorOffset(UInt32 binding, UInt32 element = 0) const override;

        /// @copydoc IDescriptorSetLayout::bindsResources
        bool bindsResources() const noexcept override;

        /// @copydoc IDescriptorSetLayout::bindsSamplers
        bool bindsSamplers() const noexcept override;

        /// @copydoc DescriptorSetLayout::free
        void free(const VulkanDescriptorSet& descriptorSet) const override;

    private:
        /// @copydoc DescriptorSetLayout::allocateDescriptorSet
        UniquePtr<VulkanDescriptorSet> allocateDescriptorSet(UInt32 unboundedArraySize) const override;
    };

    /// @brief Implements the Vulkan @ref IPushConstantsRange.
    ///
    /// @see @ref VulkanPushConstantsLayout
    class LITEFX_VULKAN_API VulkanPushConstantsRange final : public IPushConstantsRange {
        LITEFX_IMPLEMENTATION(VulkanPushConstantsRangeImpl);

    public:
        /// @brief Initializes a new push constants range.
        ///
        /// @param shaderStages The shader stages, that access the push constants from the range.
        /// @param offset The offset relative to the parent push constants backing memory that marks the beginning of the range.
        /// @param size The size of the push constants range.
        /// @param space The space from which the push constants of the range will be accessible in the shader.
        /// @param binding The register from which the push constants of the range will be accessible in the shader.
        explicit VulkanPushConstantsRange(ShaderStage shaderStages, UInt32 offset, UInt32 size, UInt32 space, UInt32 binding);

        VulkanPushConstantsRange(VulkanPushConstantsRange&&) noexcept;
        VulkanPushConstantsRange(const VulkanPushConstantsRange&);
        VulkanPushConstantsRange& operator=(VulkanPushConstantsRange&&) noexcept;
        VulkanPushConstantsRange& operator=(const VulkanPushConstantsRange&);
        ~VulkanPushConstantsRange() noexcept override;

    public:
        /// @copydoc IPushConstantsRange::space
        UInt32 space() const noexcept override;

        /// @copydoc IPushConstantsRange::binding
        UInt32 binding() const noexcept override;

        /// @copydoc IPushConstantsRange::offset
        UInt32 offset() const noexcept override;

        /// @copydoc IPushConstantsRange::size
        UInt32 size() const noexcept override;

        /// @copydoc IPushConstantsRange::stageMask
        ShaderStage stageMask() const noexcept override;
    };

    /// @brief Implements the Vulkan @ref PushConstantsLayout.
    ///
    /// @see @ref VulkanPushConstantsRange
    /// @see @ref VulkanPushConstantsLayoutBuilder
    /// @see @ref VulkanPushConstantsLayoutBuilder
    class LITEFX_VULKAN_API VulkanPushConstantsLayout final : public PushConstantsLayout<VulkanPushConstantsRange> {
        LITEFX_IMPLEMENTATION(VulkanPushConstantsLayoutImpl);
        LITEFX_BUILDER(VulkanPushConstantsLayoutBuilder);
        friend class VulkanPipelineLayout;

    public:
        /// @brief Initializes a new push constants layout.
        ///
        /// @param ranges The ranges contained by the layout.
        /// @param size The overall size (in bytes) of the push constants backing memory.
        explicit VulkanPushConstantsLayout(Enumerable<UniquePtr<VulkanPushConstantsRange>>&& ranges, UInt32 size);
        
        VulkanPushConstantsLayout(VulkanPushConstantsLayout&&) noexcept;
        VulkanPushConstantsLayout(const VulkanPushConstantsLayout&) = delete;
        VulkanPushConstantsLayout& operator=(VulkanPushConstantsLayout&&) noexcept;
        VulkanPushConstantsLayout& operator=(const VulkanPushConstantsLayout&) = delete;
        ~VulkanPushConstantsLayout() noexcept override;

    private:
        /// @brief Initializes a new push constants layout.
        ///
        /// @param size The overall size (in bytes) of the push constants backing memory.
        explicit VulkanPushConstantsLayout(UInt32 size);
    
    public:
        /// @copydoc IPushConstantsLayout::size
        UInt32 size() const noexcept override;

        /// @copydoc PushConstantsLayout::ranges
        const Array<UniquePtr<VulkanPushConstantsRange>>& ranges() const override;
    };

    /// @brief Implements a Vulkan @ref PipelineLayout.
    ///
    /// @see @ref VulkanPipelineLayoutBuilder
    class LITEFX_VULKAN_API VulkanPipelineLayout final : public PipelineLayout<VulkanDescriptorSetLayout, VulkanPushConstantsLayout> {
        LITEFX_IMPLEMENTATION(VulkanPipelineLayoutImpl);
        LITEFX_BUILDER(VulkanPipelineLayoutBuilder);
        friend struct SharedObject::Allocator<VulkanPipelineLayout>;

    public:
        // TODO: Remove those once DXC's native descriptor heap lowering is used.
        static constexpr UInt32 DESCRIPTOR_HEAP_SPACE = 31u;
        static constexpr UInt32 RESOURCE_HEAP_BINDING = 0u;
        static constexpr UInt32 SAMPLER_HEAP_BINDING = 1u;

    private:
        /// @brief Initializes a new Vulkan render pipeline layout.
        ///
        /// @param device The parent device, the layout is created from.
        /// @param descriptorSetLayouts The descriptor set layouts used by the pipeline.
        /// @param pushConstantsLayout The push constants layout used by the pipeline.
        /// @param directResourceHeapAccess Indicates if the pipeline uses direct access to the global resource descriptor heap (`ResourceDescriptorHeap`).
        /// @param directSamplerHeapAccess Indicates if the pipeline uses direct access to the global sampler descriptor heap (`SamplerDescriptorHeap`).
        explicit VulkanPipelineLayout(const VulkanDevice& device, const Enumerable<SharedPtr<VulkanDescriptorSetLayout>>& descriptorSetLayouts, UniquePtr<VulkanPushConstantsLayout>&& pushConstantsLayout, bool directResourceHeapAccess = false, bool directSamplerHeapAccess = false);

        /// @brief Initializes a new Vulkan render pipeline layout.
        ///
        /// @param device The parent device, the layout is created from.
        explicit VulkanPipelineLayout(const VulkanDevice& device) noexcept;

    private:
        VulkanPipelineLayout(VulkanPipelineLayout&&) noexcept = delete;
        VulkanPipelineLayout(const VulkanPipelineLayout&) = delete;
        VulkanPipelineLayout& operator=(VulkanPipelineLayout&&) noexcept = delete;
        VulkanPipelineLayout& operator=(const VulkanPipelineLayout&) = delete;

    public:
        ~VulkanPipelineLayout() noexcept override = default;

    public:
        /// @brief Creates a new Vulkan render pipeline layout.
        ///
        /// @param device The parent device, the layout is created from.
        /// @param descriptorSetLayouts The descriptor set layouts used by the pipeline.
        /// @param pushConstantsLayout The push constants layout used by the pipeline.
        /// @param directResourceHeapAccess Indicates if the pipeline uses direct access to the global resource descriptor heap (`ResourceDescriptorHeap`).
        /// @param directSamplerHeapAccess Indicates if the pipeline uses direct access to the global sampler descriptor heap (`SamplerDescriptorHeap`).
        /// @return A shared pointer to the newly created pipeline layout instance.
        static inline auto create(const VulkanDevice& device, const Enumerable<SharedPtr<VulkanDescriptorSetLayout>>& descriptorSetLayouts, UniquePtr<VulkanPushConstantsLayout>&& pushConstantsLayout, bool directResourceHeapAccess = false, bool directSamplerHeapAccess = false) {
            return SharedObject::create<VulkanPipelineLayout>(device, descriptorSetLayouts, std::move(pushConstantsLayout), directResourceHeapAccess, directSamplerHeapAccess);
        }

    private:
        /// @brief Creates a new Vulkan render pipeline layout.
        ///
        /// @param device The parent device, the layout is created from.
        /// @return A shared pointer to the newly created pipeline layout instance.
        static inline auto create(const VulkanDevice& device) {
            return SharedObject::create<VulkanPipelineLayout>(device);
        }

        // Vulkan Pipeline Layout
    public:
        /// @brief Returns a reference to the pipeline's descriptor set binding mappings.
        /// 
        /// @return A reference to the pipeline's descriptor set binding mappings.
        const VkShaderDescriptorSetAndBindingMappingInfoEXT& mappingInfo() const noexcept;

        /// @brief Returns the push data offset for a descriptor set at @p space on the descriptor heap referred to by @p heap.
        ///
        /// @param space The descriptor set size.
        /// @param heap The descriptor heap type.
        Optional<UInt32> pushDataOffset(UInt32 space, DescriptorHeapType heap) const;

        // PipelineLayout interface.
    public:
        /// @brief Returns a reference to the parent device.
        ///
        /// @return A reference to the parent device.
        const VulkanDevice& device() const noexcept /*override*/;

        /// @copydoc PipelineLayout::descriptorSet
        const VulkanDescriptorSetLayout& descriptorSet(UInt32 space) const override;

        /// @copydoc PipelineLayout::descriptorSets
        const Array<SharedPtr<const VulkanDescriptorSetLayout>>& descriptorSets() const override;

        /// @copydoc PipelineLayout::pushConstants
        const VulkanPushConstantsLayout* pushConstants() const noexcept override;

        /// @copydoc IPipelineLayout::dynamicResourceHeapAccess
        bool dynamicResourceHeapAccess() const override;

        /// @copydoc IPipelineLayout::dynamicSamplerHeapAccess
        bool dynamicSamplerHeapAccess() const override;
    };

    /// @brief Implements the Vulkan input assembler state.
    ///
    /// @see @ref VulkanInputAssemblerBuilder
    class LITEFX_VULKAN_API VulkanInputAssembler final : public InputAssembler<VulkanVertexBufferLayout, VulkanIndexBufferLayout> {
        LITEFX_IMPLEMENTATION(VulkanInputAssemblerImpl);
        LITEFX_BUILDER(VulkanInputAssemblerBuilder);
        friend struct SharedObject::Allocator<VulkanInputAssembler>;

	private:
        /// @brief Initializes a new Vulkan input assembler state.
        ///
        /// @param vertexBufferLayouts The vertex buffer layouts supported by the input assembler state. Each layout must have a unique binding.
        /// @param controlPoints The number of control points in a patch primitive. Ignored if @p primitiveTopology is not `PrimitiveTopology::PatchList`. Must be a value between 1 and 32.
        explicit VulkanInputAssembler(PrimitiveTopology primitiveTopology, UInt32 controlPoints = 1);

		/// @brief Initializes a new Vulkan input assembler state.
		///
		/// @param vertexBufferLayouts The vertex buffer layouts supported by the input assembler state. Each layout must have a unique binding.
		/// @param indexBufferLayout The index buffer layout.
		/// @param primitiveTopology The primitive topology.
        /// @param controlPoints The number of control points in a patch primitive. Ignored if @p primitiveTopology is not `PrimitiveTopology::PatchList`. Must be a value between 1 and 32.
		explicit VulkanInputAssembler(Enumerable<SharedPtr<VulkanVertexBufferLayout>>&& vertexBufferLayouts, SharedPtr<VulkanIndexBufferLayout>&& indexBufferLayout = nullptr, PrimitiveTopology primitiveTopology = PrimitiveTopology::TriangleList, UInt32 controlPoints = 1);

        /// @brief Initializes a new Vulkan input assembler state.
        explicit VulkanInputAssembler();

    private:
        VulkanInputAssembler(VulkanInputAssembler&&) noexcept;
		VulkanInputAssembler(const VulkanInputAssembler&);
        VulkanInputAssembler& operator=(VulkanInputAssembler&&) noexcept;
        VulkanInputAssembler& operator=(const VulkanInputAssembler&);

    public:
		~VulkanInputAssembler() noexcept override;

    public:
        /// @brief Creates a new Vulkan input assembler state.
        ///
        /// @param primitiveTopology The primitive topology.
        /// @param controlPoints The number of control points in a patch primitive. Ignored if @p primitiveTopology is not `PrimitiveTopology::PatchList`. Must be a value between 1 and 32.
        /// @return A shared pointer to the newly created input assembler instance.
        static inline auto create(PrimitiveTopology primitiveTopology, UInt32 controlPoints = 1) {
            return SharedObject::create<VulkanInputAssembler>(primitiveTopology, controlPoints);
        }

        /// @brief Creates a new Vulkan input assembler state.
        ///
        /// @param vertexBufferLayouts The vertex buffer layouts supported by the input assembler state. Each layout must have a unique binding.
        /// @param indexBufferLayout The index buffer layout.
        /// @param primitiveTopology The primitive topology.
        /// @param controlPoints The number of control points in a patch primitive. Ignored if @p primitiveTopology is not `PrimitiveTopology::PatchList`. Must be a value between 1 and 32.
        /// @return A shared pointer to the newly created input assembler instance.
        static inline auto create(Enumerable<SharedPtr<VulkanVertexBufferLayout>>&& vertexBufferLayouts, SharedPtr<VulkanIndexBufferLayout>&& indexBufferLayout = nullptr, PrimitiveTopology primitiveTopology = PrimitiveTopology::TriangleList, UInt32 controlPoints = 1) {
            return SharedObject::create<VulkanInputAssembler>(std::move(vertexBufferLayouts), std::move(indexBufferLayout), primitiveTopology, controlPoints);
        }

        /// @brief Creates a new Vulkan input assembler state as a copy from another one.
        ///
        /// @param other The input assembler state to copy.
        /// @return A shared pointer to the newly created input assembler instance.
        static inline auto create(const VulkanInputAssembler& other) {
            return SharedObject::create<VulkanInputAssembler>(other);
        }

    private:
        /// @brief Creates a new Vulkan input assembler state.
        ///
        /// @return A shared pointer to the newly created input assembler instance.
        static inline auto create() {
            return SharedObject::create<VulkanInputAssembler>();
        }

    public:
        /// @copydoc InputAssembler::vertexBufferLayouts
        Enumerable<const VulkanVertexBufferLayout&> vertexBufferLayouts() const override;

		/// @copydoc InputAssembler::vertexBufferLayout
		const VulkanVertexBufferLayout& vertexBufferLayout(UInt32 binding) const override;

		/// @copydoc InputAssembler::indexBufferLayout
		const VulkanIndexBufferLayout* indexBufferLayout() const noexcept override;

        /// @copydoc IInputAssembler::topology
        PrimitiveTopology topology() const noexcept override;

        /// @copydoc IInputAssembler::controlPoints
        UInt32 controlPoints() const noexcept override;
    };

    /// @brief Implements a Vulkan @ref IRasterizer.
    ///
    /// @see @ref VulkanRasterizerBuilder
    class LITEFX_VULKAN_API VulkanRasterizer final : public Rasterizer {
        LITEFX_BUILDER(VulkanRasterizerBuilder);
        friend struct SharedObject::Allocator<VulkanRasterizer>;

    private:
        /// @brief Initializes a new Vulkan rasterizer state.
        ///
        /// @param polygonMode The polygon mode used by the pipeline.
        /// @param cullMode The cull mode used by the pipeline.
        /// @param cullOrder The cull order used by the pipeline.
        /// @param lineWidth The line width used by the pipeline.
        /// @param depthClip The depth clip toggle of the rasterizer state.
        /// @param depthStencilState The rasterizer depth/stencil state.
        /// @param conservativeRasterization Toggles the use of conservative rasterization in the rasterizer.
        explicit VulkanRasterizer(PolygonMode polygonMode, CullMode cullMode, CullOrder cullOrder, Float lineWidth = 1.f, bool depthClip = true, const DepthStencilState& depthStencilState = {}, bool conservativeRasterization = false) noexcept;

        /// @brief Initializes a new Vulkan rasterizer state.
        explicit VulkanRasterizer() noexcept;

    private:
        VulkanRasterizer(VulkanRasterizer&&) noexcept = delete;
        VulkanRasterizer(const VulkanRasterizer&) = default;
        VulkanRasterizer& operator=(VulkanRasterizer&&) noexcept = delete;
        VulkanRasterizer& operator=(const VulkanRasterizer&) = delete;

    public:
        ~VulkanRasterizer() noexcept override;

    public:
        /// @brief Creates a new Vulkan rasterizer state.
        ///
        /// @param polygonMode The polygon mode used by the pipeline.
        /// @param cullMode The cull mode used by the pipeline.
        /// @param cullOrder The cull order used by the pipeline.
        /// @param lineWidth The line width used by the pipeline.
        /// @param depthClip The depth clip toggle of the rasterizer state.
        /// @param depthStencilState The rasterizer depth/stencil state.
        /// @param conservativeRasterization Toggles the use of conservative rasterization in the rasterizer.
        /// @return A shared pointer to the newly created rasterizer instance.
        static inline auto create(PolygonMode polygonMode, CullMode cullMode, CullOrder cullOrder, Float lineWidth = 1.f, bool depthClip = true, const DepthStencilState& depthStencilState = {}, bool conservativeRasterization = false) {
            return SharedObject::create<VulkanRasterizer>(polygonMode, cullMode, cullOrder, lineWidth, depthClip, depthStencilState, conservativeRasterization);
        }

        /// @brief Creates a new Vulkan rasterizer state by copying an existing one.
        ///
        /// @param other The rasterizer state to copy.
        /// @return A shared pointer to the newly created rasterizer instance.
        static inline auto create(const VulkanRasterizer& other) {
            return SharedObject::create<VulkanRasterizer>(other);
        }

    private:
        /// @brief Creates a new Vulkan rasterizer state.
        ///
        /// @return A shared pointer to the newly created rasterizer instance.
        static inline auto create() {
            return SharedObject::create<VulkanRasterizer>();
        }

    public:
        /// @brief Sets the line width on the rasterizer.
        ///
        /// Note that updating the line width requires the "wide lines" feature to be available. If it is not, the line width **must** be `1.0`. This constraint is not enforced by the engine and you are
        /// responsible of making sure that it is fulfilled.
        ///
        /// Furthermore, note that the DirectX 12 back-end does have any representation for the line width concept. Thus you should only use the line width, if you plan to only support Vulkan.
        ///
        /// @return A reference to the line width.
        /// @see https://www.khronos.org/registry/vulkan/specs/1.2-extensions/html/vkspec.html#features-wideLines
        void updateLineWidth(Float lineWidth) noexcept;
    };

    /// @brief Defines the base class for Vulkan pipeline state objects.
    ///
    /// @see @ref VulkanRenderPipeline
    /// @see @ref VulkanComputePipeline
    class LITEFX_VULKAN_API VulkanPipelineState : public virtual Pipeline<VulkanPipelineLayout, VulkanShaderProgram>, public Resource<VkPipeline> {
    protected:
        using Resource<VkPipeline>::Resource;

        VulkanPipelineState(VulkanPipelineState&&) noexcept = default;
        VulkanPipelineState(const VulkanPipelineState&) = delete;
        VulkanPipelineState& operator=(VulkanPipelineState&&) noexcept = default;
        VulkanPipelineState& operator=(const VulkanPipelineState&) = delete;

    public:
        ~VulkanPipelineState() noexcept override = default;

    public:
        /// @brief Returns the type of the pipeline.
        ///
        /// @return The type of the pipeline.
        virtual VkPipelineBindPoint pipelineType() const noexcept = 0;

        /// @brief Sets the current pipeline state on the @p commandBuffer.
        ///
        /// @param commandBuffer The command buffer to set the current pipeline state on.
        virtual void use(const VulkanCommandBuffer& commandBuffer) const = 0;
    };

    /// @brief Implement a Vulkan @ref ICommandAllocatorHandle.
    class LITEFX_VULKAN_API IVulkanCommandAllocatorHandle : public ICommandAllocatorHandle {
    protected:
        IVulkanCommandAllocatorHandle() = default;
        IVulkanCommandAllocatorHandle(const IVulkanCommandAllocatorHandle&) = delete;
        IVulkanCommandAllocatorHandle(IVulkanCommandAllocatorHandle&&) noexcept = delete;
        IVulkanCommandAllocatorHandle& operator=(const IVulkanCommandAllocatorHandle&) = delete;
        IVulkanCommandAllocatorHandle& operator=(IVulkanCommandAllocatorHandle&&) noexcept = delete;

    public:
        ~IVulkanCommandAllocatorHandle() noexcept override = default;

    public:
        /// @brief Returns the handle of the underlying command buffer associated with the allocator.
        /// 
        /// @return The handle of the underlying command buffer associated with the allocator.
        virtual VkCommandBuffer commandBuffer() const noexcept = 0;
    };

    /// @brief Records commands for a @ref VulkanQueue
    ///
    /// @see @ref VulkanQueue
    class LITEFX_VULKAN_API VulkanCommandBuffer final : public CommandBuffer<VulkanCommandBuffer, IVulkanBuffer, IVulkanVertexBuffer, IVulkanIndexBuffer, IVulkanImage, VulkanBarrier, VulkanPipelineState, VulkanBottomLevelAccelerationStructure, VulkanTopLevelAccelerationStructure>, public Resource<VkCommandBuffer> {
        LITEFX_IMPLEMENTATION(VulkanCommandBufferImpl);
        friend struct SharedObject::Allocator<VulkanCommandBuffer>;
        friend class VulkanQueue;
        friend class VulkanRenderPass;

    public:
        using base_type = CommandBuffer<VulkanCommandBuffer, IVulkanBuffer, IVulkanVertexBuffer, IVulkanIndexBuffer, IVulkanImage, VulkanBarrier, VulkanPipelineState, VulkanBottomLevelAccelerationStructure, VulkanTopLevelAccelerationStructure>;
        using base_type::dispatch;
        using base_type::dispatchIndirect;
        using base_type::dispatchMesh;
        using base_type::draw;
        using base_type::drawIndirect;
        using base_type::drawIndexed;
        using base_type::drawIndexedIndirect;
        using base_type::barrier;
        using base_type::transfer;
        using base_type::bind;
        using base_type::use;
        using base_type::pushConstants;
        using base_type::buildAccelerationStructure;
        using base_type::updateAccelerationStructure;
        using base_type::copyAccelerationStructure;

    private:
        /// @brief Initializes a command buffer from a command queue.
        ///
        /// @param queue The parent command queue, the buffer gets submitted to.
        /// @param primary `true`, if the command buffer is a primary command buffer.
        explicit VulkanCommandBuffer(const VulkanQueue& queue, bool primary = true);

        /// @brief Creates a secondary command buffer that continues the active render pass.
        ///
        /// @param queue The parent command queue, the buffer gets submitted to.
        /// @param renderPass The render pass to continue on the command buffer.
        explicit VulkanCommandBuffer(const VulkanQueue& queue, const VulkanRenderPass& renderPass);

    private:
        VulkanCommandBuffer(VulkanCommandBuffer&&) noexcept = delete;
        VulkanCommandBuffer(const VulkanCommandBuffer&) = delete;
        VulkanCommandBuffer& operator=(VulkanCommandBuffer&&) noexcept = delete;
        VulkanCommandBuffer& operator=(const VulkanCommandBuffer&) = delete;
        
    public:
        ~VulkanCommandBuffer() noexcept override = default;

        // Factory method.
    public:
        /// @brief Initializes a command buffer from a command queue.
        ///
        /// @param queue The parent command queue, the buffer gets submitted to.
        /// @param primary `true`, if the command buffer is a primary command buffer.
        static inline SharedPtr<VulkanCommandBuffer> create(const VulkanQueue& queue, bool primary = true) {
            return SharedObject::create<VulkanCommandBuffer>(queue, primary);
        }

    private:
        /// @brief Initializes a secondary command buffer from a command queue that continues a render pass.
        ///
        /// @param queue The parent command queue, the buffer gets submitted to.
        /// @param renderPass The render pass to continue on the command buffer.
        static inline SharedPtr<VulkanCommandBuffer> create(const VulkanQueue& queue, const VulkanRenderPass& renderPass) {
            return SharedObject::create<VulkanCommandBuffer>(queue, renderPass);
        }

        // Vulkan Command Buffer interface.
    private:
        void end() const;

        // CommandBuffer interface.
    public:
        /// @copydoc ICommandBuffer::queue
        SharedPtr<const VulkanQueue> queue() const noexcept;

        /// @copydoc ICommandBuffer::trackedResources
        const TrackedResources& trackedResources() const noexcept override;

        /// @copydoc ICommandBuffer::track(SharedPtr<const IBuffer>) const
        void track(SharedPtr<const IBuffer> buffer) const override;

        /// @copydoc ICommandBuffer::track(SharedPtr<const IImage>) const
        void track(SharedPtr<const IImage> image) const override;

        /// @copydoc ICommandBuffer::track(SharedPtr<const ISampler>) const
        void track(SharedPtr<const ISampler> sampler) const override;

        /// @copydoc ICommandBuffer::track(UniquePtr<const IDescriptorSet>&&) const
        void track(UniquePtr<const IDescriptorSet>&& descriptorSet) const override;

        /// @copydoc ICommandBuffer::track(UniquePtr<const IDescriptorRange>&&) const
        void track(UniquePtr<const IDescriptorRange>&& descriptorRange) const override;

        /// @copydoc ICommandBuffer::secondary
        bool secondary() const noexcept override;

        /// @copydoc ICommandBuffer::recording
        bool recording() const noexcept override;

        /// @copydoc ICommandBuffer::setViewports(Span<const IViewport*>) const
        void setViewports(Span<const IViewport*> viewports) const override;

        /// @copydoc ICommandBuffer::setViewports(const IViewport*) const
        void setViewports(const IViewport* viewport) const override;

        /// @copydoc ICommandBuffer::setScissors(Span<const IScissor*>) const
        void setScissors(Span<const IScissor*> scissors) const override;

        /// @copydoc ICommandBuffer::setScissors(const IScissor*) const
        void setScissors(const IScissor* scissor) const override;

        /// @copydoc ICommandBuffer::setBlendFactors
        void setBlendFactors(const Vector4f& blendFactors) const noexcept override;

        /// @copydoc ICommandBuffer::setStencilRef
        void setStencilRef(UInt32 stencilRef) const noexcept override;

        /// @copydoc ICommandBuffer::setDepthBounds
        void setDepthBounds(Float minBounds, Float maxBounds) const noexcept override;

        /// @copydoc ICommandBuffer::submit
        UInt64 submit() const override;

        /// @copydoc CommandBuffer::makeBarrier
        [[nodiscard]] UniquePtr<VulkanBarrier> makeBarrier(PipelineStage syncBefore, PipelineStage syncAfter) const override;

        /// @copydoc CommandBuffer::barrier
        void barrier(const VulkanBarrier& barrier) const noexcept override;

        /// @copydoc CommandBuffer::transfer(const buffer_type&, const buffer_type&, UInt32, UInt32, UInt32) const
        void transfer(const IVulkanBuffer& source, const IVulkanBuffer& target, UInt32 sourceElement = 0, UInt32 targetElement = 0, UInt32 elements = 1) const override;

        /// @copydoc CommandBuffer::transfer(const void* const, size_t, const buffer_type&, UInt32, UInt32) const
        void transfer(const void* const data, size_t size, const IVulkanBuffer& target, UInt32 targetElement = 0, UInt32 elements = 1) const override;

        /// @copydoc CommandBuffer::transfer(Span<const void* const>, size_t, const buffer_type&, UInt32) const
        void transfer(Span<const void* const> data, size_t elementSize, const IVulkanBuffer& target, UInt32 firstElement = 0) const override;

        /// @copydoc CommandBuffer::transfer(const buffer_type&, const image_type&, UInt32, UInt32, UInt32) const
        void transfer(const IVulkanBuffer& source, const IVulkanImage& target, UInt32 sourceElement = 0, UInt32 firstSubresource = 0, UInt32 subresources = 1) const override;

        /// @copydoc CommandBuffer::transfer(const void* const, size_t, const image_type&, UInt32) const
        void transfer(const void* const data, size_t size, const IVulkanImage& target, UInt32 subresource = 0) const override;

        /// @copydoc CommandBuffer::transfer(Span<const void* const>, size_t, const image_type&, UInt32, UInt32) const
        void transfer(Span<const void* const> data, size_t elementSize, const IVulkanImage& target, UInt32 firstSubresource = 0, UInt32 subresources = 1) const override;

        /// @copydoc CommandBuffer::transfer(const image_type&, const image_type&, UInt32, UInt32, UInt32) const
        void transfer(const IVulkanImage& source, const IVulkanImage& target, UInt32 sourceSubresource = 0, UInt32 targetSubresource = 0, UInt32 subresources = 1) const override;

        /// @copydoc CommandBuffer::transfer(const image_type&, const buffer_type&, UInt32, UInt32, UInt32) const
        void transfer(const IVulkanImage& source, const IVulkanBuffer& target, UInt32 firstSubresource = 0, UInt32 targetElement = 0, UInt32 subresources = 1) const override;

        /// @copydoc CommandBuffer::transfer(const SharedPtr<const buffer_type>&, const buffer_type&, UInt32, UInt32, UInt32) const
        void transfer(const SharedPtr<const IVulkanBuffer>& source, const IVulkanBuffer& target, UInt32 sourceElement = 0, UInt32 targetElement = 0, UInt32 elements = 1) const override;

        /// @copydoc CommandBuffer::transfer(const SharedPtr<const buffer_type>&, const image_type&, UInt32, UInt32, UInt32) const
        void transfer(const SharedPtr<const IVulkanBuffer>& source, const IVulkanImage& target, UInt32 sourceElement = 0, UInt32 firstSubresource = 0, UInt32 elements = 1) const override;

        /// @copydoc CommandBuffer::transfer(const SharedPtr<const image_type>&, const image_type&, UInt32, UInt32, UInt32) const
        void transfer(const SharedPtr<const IVulkanImage>& source, const IVulkanImage& target, UInt32 sourceSubresource = 0, UInt32 targetSubresource = 0, UInt32 subresources = 1) const override;

        /// @copydoc CommandBuffer::transfer(const SharedPtr<const image_type>&, const buffer_type&, UInt32, UInt32, UInt32) const
        void transfer(const SharedPtr<const IVulkanImage>& source, const IVulkanBuffer& target, UInt32 firstSubresource = 0, UInt32 targetElement = 0, UInt32 subresources = 1) const override;

        /// @copydoc CommandBuffer::use
        void use(const VulkanPipelineState& pipeline) const noexcept override;

		/// @copydoc CommandBuffer::bind(const descriptor_set_type&) const
		void bind(const VulkanDescriptorSet& descriptorSet) const override;

        /// @copydoc CommandBuffer::bind(Span<const descriptor_set_type*>) const
        void bind(Span<const VulkanDescriptorSet*> descriptorSets) const override;

		/// @copydoc CommandBuffer::bind(const descriptor_set_type&, const pipeline_type&) const
		void bind(const VulkanDescriptorSet& descriptorSet, const VulkanPipelineState& pipeline) const override;

        /// @copydoc CommandBuffer::bind(Span<const descriptor_set_type*>, const pipeline_type&) const
        void bind(Span<const VulkanDescriptorSet*> descriptorSets, const VulkanPipelineState& pipeline) const override;

        /// @copydoc CommandBuffer::bind(const vertex_buffer_type&) const
        void bind(const IVulkanVertexBuffer& buffer) const noexcept override;

        /// @copydoc CommandBuffer::bind(const index_buffer_type&) const
        void bind(const IVulkanIndexBuffer& buffer) const noexcept override;

        /// @copydoc ICommandBuffer::dispatch(const Vector3u&) const
        void dispatch(const Vector3u& threadCount) const noexcept override;

        /// @copydoc CommandBuffer::dispatchIndirect
        void dispatchIndirect(const IVulkanBuffer& batchBuffer, UInt32 batchCount, UInt64 offset = 0) const noexcept override;

        /// @copydoc ICommandBuffer::dispatchMesh(const Vector3u&) const
        void dispatchMesh(const Vector3u& threadCount) const noexcept override;

        /// @copydoc CommandBuffer::dispatchMeshIndirect(const buffer_type&, UInt32, UInt64) const
        void dispatchMeshIndirect(const IVulkanBuffer& batchBuffer, UInt32 batchCount, UInt64 offset = 0) const noexcept override;

        /// @copydoc CommandBuffer::dispatchMeshIndirect(const buffer_type&, const buffer_type&, UInt64, UInt64, UInt32) const
        void dispatchMeshIndirect(const IVulkanBuffer& batchBuffer, const IVulkanBuffer& countBuffer, UInt64 offset = 0, UInt64 countOffset = 0, UInt32 maxBatches = std::numeric_limits<UInt32>::max()) const noexcept override;

        /// @copydoc ICommandBuffer::draw(UInt32, UInt32, UInt32, UInt32) const
        void draw(UInt32 vertices, UInt32 instances = 1, UInt32 firstVertex = 0, UInt32 firstInstance = 0) const noexcept override;

        /// @copydoc CommandBuffer::drawIndirect(const buffer_type&, UInt32, UInt64) const
        void drawIndirect(const IVulkanBuffer& batchBuffer, UInt32 batchCount, UInt64 offset = 0) const noexcept override;

        /// @copydoc CommandBuffer::drawIndirect(const buffer_type&, const buffer_type&, UInt64, UInt64, UInt32) const
        void drawIndirect(const IVulkanBuffer& batchBuffer, const IVulkanBuffer& countBuffer, UInt64 offset = 0, UInt64 countOffset = 0, UInt32 maxBatches = std::numeric_limits<UInt32>::max()) const noexcept override;

        /// @copydoc ICommandBuffer::drawIndexed(UInt32, UInt32, UInt32, Int32, UInt32) const
        void drawIndexed(UInt32 indices, UInt32 instances = 1, UInt32 firstIndex = 0, Int32 vertexOffset = 0, UInt32 firstInstance = 0) const noexcept override;

        /// @copydoc CommandBuffer::drawIndexedIndirect(const buffer_type&, UInt32, UInt64) const
        void drawIndexedIndirect(const IVulkanBuffer& batchBuffer, UInt32 batchCount, UInt64 offset = 0) const noexcept override;

        /// @copydoc CommandBuffer::drawIndexedIndirect(const buffer_type&, const buffer_type&, UInt64, UInt64, UInt32) const
        void drawIndexedIndirect(const IVulkanBuffer& batchBuffer, const IVulkanBuffer& countBuffer, UInt64 offset = 0, UInt64 countOffset = 0, UInt32 maxBatches = std::numeric_limits<UInt32>::max()) const noexcept override;

        /// @copydoc CommandBuffer::pushConstants
        void pushConstants(const VulkanPushConstantsLayout& layout, const void* const memory) const override;

        /// @copydoc ICommandBuffer::writeTimingEvent
        void writeTimingEvent(const SharedPtr<const TimingEvent>& timingEvent) const override;

        /// @copydoc ICommandBuffer::execute(const SharedPtr<const ICommandBuffer>&) const
        void execute(const SharedPtr<const VulkanCommandBuffer>& commandBuffer) const override;

        /// @copydoc ICommandBuffer::execute(Enumerable<SharedPtr<const ICommandBuffer>>) const
        void execute(Enumerable<SharedPtr<const VulkanCommandBuffer>> commandBuffers) const override;

        /// @copydoc CommandBuffer::buildAccelerationStructure(bottom_level_acceleration_structure_type&, const SharedPtr<const buffer_type>&, const buffer_type&, UInt64) const
        void buildAccelerationStructure(VulkanBottomLevelAccelerationStructure& blas, const SharedPtr<const IVulkanBuffer>& scratchBuffer, const IVulkanBuffer& buffer, UInt64 offset) const override;

        /// @copydoc CommandBuffer::buildAccelerationStructure(top_level_acceleration_structure_type&, const SharedPtr<const buffer_type>&, const buffer_type&, UInt64) const
        void buildAccelerationStructure(VulkanTopLevelAccelerationStructure& tlas, const SharedPtr<const IVulkanBuffer>& scratchBuffer, const IVulkanBuffer& buffer, UInt64 offset) const override;

        /// @copydoc CommandBuffer::updateAccelerationStructure(bottom_level_acceleration_structure_type&, const SharedPtr<const buffer_type>&, const buffer_type&, UInt64) const
        void updateAccelerationStructure(VulkanBottomLevelAccelerationStructure& blas, const SharedPtr<const IVulkanBuffer>& scratchBuffer, const IVulkanBuffer& buffer, UInt64 offset) const override;

        /// @copydoc CommandBuffer::updateAccelerationStructure(top_level_acceleration_structure_type&, const SharedPtr<const buffer_type>&, const buffer_type&, UInt64) const
        void updateAccelerationStructure(VulkanTopLevelAccelerationStructure& tlas, const SharedPtr<const IVulkanBuffer>& scratchBuffer, const IVulkanBuffer& buffer, UInt64 offset) const override;

        /// @copydoc CommandBuffer::copyAccelerationStructure(const bottom_level_acceleration_structure_type&, const bottom_level_acceleration_structure_type&, bool) const
        void copyAccelerationStructure(const VulkanBottomLevelAccelerationStructure& from, const VulkanBottomLevelAccelerationStructure& to, bool compress = false) const noexcept override;

        /// @copydoc CommandBuffer::copyAccelerationStructure(const top_level_acceleration_structure_type&, const top_level_acceleration_structure_type&, bool) const
        void copyAccelerationStructure(const VulkanTopLevelAccelerationStructure& from, const VulkanTopLevelAccelerationStructure& to, bool compress = false) const noexcept override;

        /// @copydoc CommandBuffer::traceRays(UInt32, UInt32, UInt32, const ShaderBindingTableOffsets&, const buffer_type&, const buffer_type*, const buffer_type*, const buffer_type*) const
        void traceRays(UInt32 width, UInt32 height, UInt32 depth, const ShaderBindingTableOffsets& offsets, const IVulkanBuffer& rayGenerationShaderBindingTable, const IVulkanBuffer* missShaderBindingTable, const IVulkanBuffer* hitShaderBindingTable, const IVulkanBuffer* callableShaderBindingTable) const noexcept override;

    private:
        inline SharedPtr<const ICommandQueue> getQueue() const noexcept override {
            return std::static_pointer_cast<const ICommandQueue>(this->queue());
        }

        void releaseSharedState() const override;
    };

    /// @brief Implements a Vulkan command queue.
    ///
    /// @see @ref VulkanCommandBuffer
    class LITEFX_VULKAN_API VulkanQueue final : public CommandQueue<VulkanCommandBuffer>, public Resource<VkQueue> {
        LITEFX_IMPLEMENTATION(VulkanQueueImpl);
        friend struct SharedObject::Allocator<VulkanQueue>;
        friend class VulkanCommandBuffer;

    public:
        using base_type = CommandQueue<VulkanCommandBuffer>;
        using base_type::submit;

    private:
        /// @brief Initializes the Vulkan command queue.
        ///
        /// @param device The device, commands get send to.
        /// @param type The type of the command queue.
        /// @param priority The priority, of which commands are issued on the device.
        /// @param familyId The ID of the queue family.
        /// @param queueId The ID of the queue.
        explicit VulkanQueue(const VulkanDevice& device, QueueType type, QueuePriority priority, UInt32 familyId, UInt32 queueId);

    private:
        VulkanQueue(VulkanQueue&&) noexcept = delete;
        VulkanQueue(const VulkanQueue&) = delete;
        VulkanQueue& operator=(VulkanQueue&&) noexcept = delete;
        VulkanQueue& operator=(const VulkanQueue&) = delete;

    public:
        ~VulkanQueue() noexcept override;

    public:
        /// @brief Creates a new Vulkan command queue.
        ///
        /// @param device The device, commands get send to.
        /// @param type The type of the command queue.
        /// @param priority The priority, of which commands are issued on the device.
        /// @param familyId The ID of the queue family.
        /// @param queueId The ID of the queue.
        /// @return A pointer to the newly created command queue instance.
        static inline SharedPtr<VulkanQueue> create(const VulkanDevice& device, QueueType type, QueuePriority priority, UInt32 familyId, UInt32 queueId) {
            return SharedObject::create<VulkanQueue>(device, type, priority, familyId, queueId);
        }

        // VulkanQueue interface.
    private:
        UniquePtr<IVulkanCommandAllocatorHandle> acquireCommandAllocator(bool secondaryCommandBuffer) const;

    public:
        /// @brief Returns a pointer to the device that provides this queue or `nullptr`, if the device has already been released.
        ///
        /// @return A pointer to the queue's parent device.
        SharedPtr<const VulkanDevice> device() const noexcept;

        /// @brief Returns the queue family ID.
        ///
        /// @return The queue family ID.
        UInt32 familyId() const noexcept;

        /// @brief Returns the queue ID.
        ///
        /// @return The queue ID.
        UInt32 queueId() const noexcept;

        /// @brief Returns the internal timeline semaphore used to synchronize the queue execution.
        ///
        /// @return The internal timeline semaphore.
        const VkSemaphore& timelineSemaphore() const noexcept;

        // CommandQueue interface.
    public:
        /// @copydoc ICommandQueue::priority
        QueuePriority priority() const noexcept override;

        /// @copydoc ICommandQueue::type
        QueueType type() const noexcept override;

#ifdef LITEFX_BUILD_SUPPORT_DEBUG_MARKERS
    public:
        /// @copydoc ICommandQueue::beginDebugRegion
        void beginDebugRegion(const String& label, const Vectors::ByteVector3& color = DEFAULT_DEBUG_COLOR) const override;

        /// @copydoc ICommandQueue::endDebugRegion
        void endDebugRegion() const override;

        /// @copydoc ICommandQueue::setDebugMarker
        void setDebugMarker(const String& label, const Vectors::ByteVector3& color = DEFAULT_DEBUG_COLOR) const override;
#endif // LITEFX_BUILD_SUPPORT_DEBUG_MARKERS

    public:
        /// @copydoc CommandQueue::createCommandBuffer
        SharedPtr<VulkanCommandBuffer> createCommandBuffer(bool secondary = false) const override;

        /// @copydoc CommandQueue::submit(const SharedPtr<const command_buffer_type>&) const
        UInt64 submit(const SharedPtr<const VulkanCommandBuffer>& commandBuffer) const override;

        /// @copydoc CommandQueue::submit(Enumerable<SharedPtr<const command_buffer_type>>) const
        UInt64 submit(Enumerable<SharedPtr<const VulkanCommandBuffer>> commandBuffers) const override;

        /// @copydoc ICommandQueue::waitFor(UInt64) const
        void waitFor(UInt64 fence) const override;

        /// @copydoc ICommandQueue::waitFor(const ICommandQueue&, UInt64) const
        void waitFor(const VulkanQueue& queue, UInt64 fence) const;

        /// @copydoc ICommandQueue::currentFence
        UInt64 currentFence() const noexcept override;
        
        /// @copydoc ICommandQueue::lastCompletedFence
        UInt64 lastCompletedFence() const noexcept override;

    private:
        inline void waitForQueue(const ICommandQueue& queue, UInt64 fence) const override {
            auto vkQueue = dynamic_cast<const VulkanQueue*>(&queue);

            if (vkQueue == nullptr) [[unlikely]]
                throw InvalidArgumentException("queue", "Cannot wait for queues from other backends.");

            this->waitFor(*vkQueue, fence);
        }
    };

    /// @brief Implements a Vulkan @ref RenderPipeline.
    ///
    /// @see @ref VulkanComputePipeline
    /// @see @ref VulkanRenderPipelineBuilder
    class LITEFX_VULKAN_API VulkanRenderPipeline final : public virtual VulkanPipelineState, public RenderPipeline<VulkanPipelineLayout, VulkanShaderProgram, VulkanInputAssembler, VulkanRasterizer> {
        LITEFX_IMPLEMENTATION(VulkanRenderPipelineImpl);
        LITEFX_BUILDER(VulkanRenderPipelineBuilder);

    public:
        /// @brief Initializes a new Vulkan render pipeline.
        ///
        /// @param renderPass The parent render pass.
        /// @param layout The layout of the pipeline.
        /// @param shaderProgram The shader program used by the pipeline.
        /// @param inputAssembler The input assembler state of the pipeline.
        /// @param rasterizer The rasterizer state of the pipeline.
        /// @param samples The initial multi-sampling level of the render pipeline.
        /// @param enableAlphaToCoverage Whether or not to enable Alpha-to-Coverage multi-sampling.
        /// @param name The optional name of the render pipeline.
        explicit VulkanRenderPipeline(const VulkanRenderPass& renderPass, const SharedPtr<VulkanPipelineLayout>& layout, const SharedPtr<VulkanShaderProgram>& shaderProgram, const SharedPtr<VulkanInputAssembler>& inputAssembler, const SharedPtr<VulkanRasterizer>& rasterizer, MultiSamplingLevel samples = MultiSamplingLevel::x1, bool enableAlphaToCoverage = false, const String& name = "");
        
        VulkanRenderPipeline(VulkanRenderPipeline&&) noexcept = delete;
        VulkanRenderPipeline(const VulkanRenderPipeline&) = delete;
        VulkanRenderPipeline& operator=(VulkanRenderPipeline&&) noexcept = delete;
        VulkanRenderPipeline& operator=(const VulkanRenderPipeline&) = delete;
        ~VulkanRenderPipeline() noexcept override;

    private:
        /// @brief Initializes a new Vulkan render pipeline.
        ///
        /// @param renderPass The parent render pass.
        /// @param name The optional name of the render pipeline.
        VulkanRenderPipeline(const VulkanRenderPass& renderPass, const String& name = "");

        // Pipeline interface.
    public:
        /// @copydoc Pipeline::program
        SharedPtr<const VulkanShaderProgram> program() const noexcept override;

        /// @copydoc Pipeline::layout
        SharedPtr<const VulkanPipelineLayout> layout() const noexcept override;

        // RenderPipeline interface.
    public:
        /// @copydoc RenderPipeline::inputAssembler
        SharedPtr<VulkanInputAssembler> inputAssembler() const noexcept override;

        /// @copydoc RenderPipeline::rasterizer
        SharedPtr<VulkanRasterizer> rasterizer() const noexcept override;

        /// @copydoc IRenderPipeline::alphaToCoverage
        bool alphaToCoverage() const noexcept override;

        /// @copydoc IRenderPipeline::samples
        MultiSamplingLevel samples() const noexcept override;

        /// @copydoc IRenderPipeline::updateSamples
        void updateSamples(MultiSamplingLevel samples) override;

        // VulkanPipelineState interface.
    public:
        /// @copydoc VulkanPipelineState::pipelineType
        VkPipelineBindPoint pipelineType() const noexcept override;

        /// @copydoc VulkanPipelineState::use
        void use(const VulkanCommandBuffer& commandBuffer) const override;
    };

    /// @brief Implements a Vulkan @ref ComputePipeline.
    ///
    /// @see @ref VulkanRenderPipeline
    /// @see @ref VulkanComputePipelineBuilder
    class LITEFX_VULKAN_API VulkanComputePipeline final : public virtual VulkanPipelineState, public ComputePipeline<VulkanPipelineLayout, VulkanShaderProgram> {
        LITEFX_IMPLEMENTATION(VulkanComputePipelineImpl);
        LITEFX_BUILDER(VulkanComputePipelineBuilder);

    public:
        /// @brief Initializes a new Vulkan compute pipeline.
        ///
        /// @param device The parent device.
        /// @param layout The layout of the pipeline.
        /// @param shaderProgram The shader program used by the pipeline.
        /// @param name The optional debug name of the render pipeline.
        explicit VulkanComputePipeline(const VulkanDevice& device, const SharedPtr<VulkanPipelineLayout>& layout, const SharedPtr<VulkanShaderProgram>& shaderProgram, const String& name = "");

        VulkanComputePipeline(VulkanComputePipeline&&) noexcept;
        VulkanComputePipeline(const VulkanComputePipeline&) = delete;
        VulkanComputePipeline& operator=(VulkanComputePipeline&&) noexcept;
        VulkanComputePipeline& operator=(const VulkanComputePipeline&) = delete;
        ~VulkanComputePipeline() noexcept override;

    private:
        /// @brief Initializes a new Vulkan compute pipeline.
        ///
        /// @param device The parent device.
        VulkanComputePipeline(const VulkanDevice& device) noexcept;

        // Pipeline interface.
    public:
        /// @copydoc Pipeline::program
        SharedPtr<const VulkanShaderProgram> program() const noexcept override;

        /// @copydoc Pipeline::layout
        SharedPtr<const VulkanPipelineLayout> layout() const noexcept override;

        // VulkanPipelineState interface.
    public:
        /// @copydoc VulkanPipelineState::pipelineType
        VkPipelineBindPoint pipelineType() const noexcept override;

        /// @copydoc VulkanPipelineState::use
        void use(const VulkanCommandBuffer& commandBuffer) const override;
    };
    
    /// @brief Implements a Vulkan @ref RayTracingPipeline.
    ///
    /// @see @ref VulkanRenderPipeline
    /// @see @ref VulkanRayTracingPipelineBuilder
    class LITEFX_VULKAN_API VulkanRayTracingPipeline final : public virtual VulkanPipelineState, public RayTracingPipeline<VulkanPipelineLayout, VulkanShaderProgram> {
        LITEFX_IMPLEMENTATION(VulkanRayTracingPipelineImpl);
        LITEFX_BUILDER(VulkanRayTracingPipelineBuilder);

    public:
        /// @brief Initializes a new Vulkan ray-tracing pipeline.
        ///
        /// @param device The parent device.
        /// @param layout The layout of the pipeline.
        /// @param shaderProgram The shader program used by the pipeline.
        /// @param shaderRecords The shader record collection that is used to build the shader binding table for the pipeline.
        /// @param maxRecursionDepth The maximum number of ray bounces.
        /// @param maxPayloadSize The maximum size for ray payloads in the pipeline.
        /// @param maxAttributeSize The maximum size for ray attributes in the pipeline.
        /// @param name The optional debug name of the render pipeline.
        explicit VulkanRayTracingPipeline(const VulkanDevice& device, const SharedPtr<VulkanPipelineLayout>& layout, const SharedPtr<VulkanShaderProgram>& shaderProgram, ShaderRecordCollection&& shaderRecords, UInt32 maxRecursionDepth = 10, UInt32 maxPayloadSize = 0, UInt32 maxAttributeSize = 32, const String& name = ""); // NOLINT(cppcoreguidelines-avoid-magic-numbers)

        VulkanRayTracingPipeline(VulkanRayTracingPipeline&&) noexcept;
        VulkanRayTracingPipeline(const VulkanRayTracingPipeline&) = delete;
        VulkanRayTracingPipeline& operator=(VulkanRayTracingPipeline&&) noexcept;
        VulkanRayTracingPipeline& operator=(const VulkanRayTracingPipeline&) = delete;
        ~VulkanRayTracingPipeline() noexcept override;

    private:
        /// @brief Initializes a new Vulkan ray-tracing pipeline.
        ///
        /// @param device The parent device.
        /// @param shaderRecords The shader record collection that is used to build the shader binding table for the pipeline.
        VulkanRayTracingPipeline(const VulkanDevice& device, ShaderRecordCollection&& shaderRecords) noexcept;

        // Pipeline interface.
    public:
        /// @copydoc Pipeline::program
        SharedPtr<const VulkanShaderProgram> program() const noexcept override;

        /// @copydoc Pipeline::layout
        SharedPtr<const VulkanPipelineLayout> layout() const noexcept override;

        // RayTracingPipeline interface.
    public:
        /// @copydoc IRayTracingPipeline::shaderRecords
        const ShaderRecordCollection& shaderRecords() const noexcept override;

        /// @copydoc IRayTracingPipeline::maxRecursionDepth
        UInt32 maxRecursionDepth() const noexcept override;

        /// @copydoc IRayTracingPipeline::maxPayloadSize
        UInt32 maxPayloadSize() const noexcept override;

        /// @copydoc IRayTracingPipeline::maxAttributeSize
        UInt32 maxAttributeSize() const noexcept override;

        /// @copydoc RayTracingPipeline::allocateShaderBindingTable
        SharedPtr<IVulkanBuffer> allocateShaderBindingTable(ShaderBindingTableOffsets& offsets, ShaderBindingGroup groups = ShaderBindingGroup::All) const override;

        // VulkanPipelineState interface.
    public:
        /// @copydoc VulkanPipelineState::pipelineType
        VkPipelineBindPoint pipelineType() const noexcept override;

        /// @copydoc VulkanPipelineState::use
        void use(const VulkanCommandBuffer& commandBuffer) const override;
    };

    /// @brief Implements a Vulkan frame buffer.
    ///
    /// @see @ref VulkanRenderPass
    class LITEFX_VULKAN_API VulkanFrameBuffer final : public FrameBuffer<IVulkanImage> {
        LITEFX_IMPLEMENTATION(VulkanFrameBufferImpl);
        friend struct SharedObject::Allocator<VulkanFrameBuffer>;

    public:
        using FrameBuffer::allocation_callback_type;
        using FrameBuffer::addImage;
        using FrameBuffer::mapRenderTarget;
        using FrameBuffer::mapRenderTargets;

    private:
        /// @brief Initializes a Vulkan frame buffer.
        ///
        /// @param device The device the frame buffer is allocated on.
        /// @param renderArea The initial size of the render area.
        /// @param name The name of the frame buffer.
        /// @param layers The number of layers in the frame buffer's images.
        VulkanFrameBuffer(const VulkanDevice& device, const Size2d& renderArea, StringView name = "", UInt32 layers = 1u);

        /// @brief Initializes a Vulkan frame buffer.
        ///
        /// @param device The device the frame buffer is allocated on.
        /// @param renderArea The initial size of the render area.
        /// @param allocationCallback A callback that gets invoked, when the frame buffer allocates a new image.
        /// @param name The name of the frame buffer.
        /// @param layers The number of layers in the frame buffer's images.
        /// @see @ref IFrameBuffer::allocation_callback_type
        VulkanFrameBuffer(const VulkanDevice& device, const Size2d& renderArea, allocation_callback_type allocationCallback, StringView name = "", UInt32 layers = 1u);

    private:
        VulkanFrameBuffer(VulkanFrameBuffer&&) noexcept = delete;
        VulkanFrameBuffer(const VulkanFrameBuffer&) = delete;
        VulkanFrameBuffer& operator=(VulkanFrameBuffer&&) noexcept = delete;
        VulkanFrameBuffer& operator=(const VulkanFrameBuffer&) = delete;

    public:
        ~VulkanFrameBuffer() noexcept override;

    public:
        /// @brief Initializes a Vulkan frame buffer.
        ///
        /// @param device The device the frame buffer is allocated on.
        /// @param renderArea The initial size of the render area.
        /// @param name The name of the frame buffer.
        /// @param layers The number of layers in the frame buffer's images.
        /// @return A pointer to the newly created frame buffer instance.
        static inline SharedPtr<VulkanFrameBuffer> create(const VulkanDevice& device, const Size2d& renderArea, StringView name = "", UInt32 layers = 1u) {
            return SharedObject::create<VulkanFrameBuffer>(device, renderArea, name, layers);
        }

        /// @brief Initializes a Vulkan frame buffer.
        ///
        /// @param device The device the frame buffer is allocated on.
        /// @param renderArea The initial size of the render area.
        /// @param allocationCallback A callback that gets invoked, when the frame buffer allocates a new image.
        /// @param name The name of the frame buffer.
        /// @param layers The number of layers in the frame buffer's images.
        /// @return A pointer to the newly created frame buffer instance.
        static inline SharedPtr<VulkanFrameBuffer> create(const VulkanDevice& device, const Size2d& renderArea, allocation_callback_type allocationCallback, StringView name = "", UInt32 layers = 1u) {
            return SharedObject::create<VulkanFrameBuffer>(device, renderArea, std::move(allocationCallback), name, layers);
        }

        // Vulkan frame buffer interface.
    public:
        /// @brief Returns the image view for an image at the specified index.
        ///
        /// @param imageIndex The index of the image for which the image view should be returned.
        /// @param view The frame buffer view from which to obtain the image view. `nullptr` returns the default image view covering all layers.
        /// @return The image view for the image.
        /// @throws ArgumentOutOfRangeException Thrown, if the provided image index does not address an image within the frame buffer.
        VkImageView imageView(UInt32 imageIndex, const IFrameBufferView* view = nullptr) const;

        /// @brief Returns the image view for an image with the specified name.
        ///
        /// @param imageName The name of the image for which the image view should be returned.
        /// @param view The frame buffer view from which to obtain the image view. `nullptr` returns the default image view covering all layers.
        /// @return The image view for the image.
        /// @throws InvalidArgumentException Thrown, if the provided image name does not refer to an image within the frame buffer.
        VkImageView imageView(StringView imageName, const IFrameBufferView* view = nullptr) const;

        /// @brief Returns the image view for an image mapped to the specified render target.
        ///
        /// @param renderTarget The render target for which to return the image image view.
        /// @param view The frame buffer view from which to obtain the image view. `nullptr` returns the default image view covering all layers.
        /// @return The image view for the image.
        /// @throws InvalidArgumentException Thrown, if the provided render target is not mapped to an image within the frame buffer.
        VkImageView imageView(const RenderTarget& renderTarget, const IFrameBufferView* view = nullptr) const;

        // FrameBuffer interface.
    public:
        /// @copydoc IFrameBuffer::size
        const Size2d& size() const noexcept override;

        /// @copydoc IFrameBuffer::getWidth
        size_t getWidth() const noexcept override;

        /// @copydoc IFrameBuffer::getHeight
        size_t getHeight() const noexcept override;

        /// @copydoc IFrameBuffer::layers
        UInt32 layers() const noexcept override;

        /// @copydoc IFrameBuffer::mapRenderTarget(const RenderTarget&, UInt32)
        void mapRenderTarget(const RenderTarget& renderTarget, UInt32 index) override;

        /// @copydoc IFrameBuffer::mapRenderTarget(const RenderTarget&, StringView)
        void mapRenderTarget(const RenderTarget& renderTarget, StringView name) override;

        /// @copydoc IFrameBuffer::unmapRenderTarget
        void unmapRenderTarget(const RenderTarget& renderTarget) noexcept override;

        /// @copydoc FrameBuffer::images
        const Array<SharedPtr<const IVulkanImage>>& images() const override;

        /// @copydoc IFrameBuffer::operator[](UInt32) const
        inline const IVulkanImage& operator[](UInt32 index) const override {
            return this->image(index);
        }

        /// @copydoc IFrameBuffer::image(UInt32) const
        const IVulkanImage& image(UInt32 index) const override;

        /// @copydoc IFrameBuffer::operator[](const RenderTarget&) const
        inline const IVulkanImage& operator[](const RenderTarget& renderTarget) const override {
            return this->image(renderTarget);
        }

        /// @copydoc IFrameBuffer::image(const RenderTarget&) const
        const IVulkanImage& image(const RenderTarget& renderTarget) const override;

        /// @copydoc IFrameBuffer::operator[](StringView) const
        inline const IVulkanImage& operator[](StringView renderTargetName) const override {
            return this->resolveImage(hash(renderTargetName));
        }

        /// @copydoc IFrameBuffer::image(StringView) const
        inline const IVulkanImage& image(StringView renderTargetName) const override {
            return this->resolveImage(hash(renderTargetName));
        }

        /// @copydoc IFrameBuffer::resolveImage
        const IVulkanImage& resolveImage(UInt64 hash) const override;

        /// @copydoc IFrameBuffer::addImage(const String&, Format, MultiSamplingLevel, ResourceUsage, ImageDimensions)
        void addImage(const String& name, Format format, MultiSamplingLevel samples = MultiSamplingLevel::x1, ResourceUsage usage = ResourceUsage::FrameBufferImage, ImageDimensions dimensions = ImageDimensions::DIM_2) override;

        /// @copydoc IFrameBuffer::addImage(const String&, const RenderTarget&, MultiSamplingLevel, ResourceUsage, ImageDimensions)
        void addImage(const String& name, const RenderTarget& renderTarget, MultiSamplingLevel samples = MultiSamplingLevel::x1, ResourceUsage usage = ResourceUsage::FrameBufferImage, ImageDimensions dimensions = ImageDimensions::DIM_2) override;

        /// @copydoc IFrameBuffer::createView
        SharedPtr<IFrameBufferView> createView(UInt32 firstLayer, UInt32 layers = 0u) override;

        /// @copydoc IFrameBuffer::resize
        void resize(const Size2d& renderArea) override;
    };

    /// @brief Implements a Vulkan render pass.
    ///
    /// @see @ref VulkanRenderPassBuilder
    class LITEFX_VULKAN_API VulkanRenderPass final : public RenderPass<VulkanQueue, VulkanFrameBuffer> {
        LITEFX_IMPLEMENTATION(VulkanRenderPassImpl);
        LITEFX_BUILDER(VulkanRenderPassBuilder);
        friend struct SharedObject::Allocator<VulkanRenderPass>;

    public:
        using base_type = RenderPass<VulkanQueue, VulkanFrameBuffer>;

    private:
        /// @brief Creates and initializes a new Vulkan render pass instance that executes on the default graphics queue.
        ///
        /// @param device The parent device instance.
        /// @param renderTargets The render targets that are output by the render pass.
        /// @param inputAttachments The input attachments that are read by the render pass.
        /// @param inputAttachmentSamplerBinding The binding point for the input attachment sampler.
        /// @param secondaryCommandBuffers The number of command buffers that can be used for recording multi-threaded commands during the render pass.
        /// @param viewMask A mask that identifies the enabled view instances for this render pass.
        explicit VulkanRenderPass(const VulkanDevice& device, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments = { }, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding = std::nullopt, UInt32 secondaryCommandBuffers = 1u, UInt32 viewMask = 0b0000);

        /// @brief Creates and initializes a new Vulkan render pass instance that executes on the default graphics queue.
        ///
        /// @param device The parent device instance.
        /// @param name The name of the render pass state resource.
        /// @param renderTargets The render targets that are output by the render pass.
        /// @param inputAttachments The input attachments that are read by the render pass.
        /// @param inputAttachmentSamplerBinding The binding point for the input attachment sampler.
        /// @param secondaryCommandBuffers The number of command buffers that can be used for recording multi-threaded commands during the render pass.
        /// @param viewMask A mask that identifies the enabled view instances for this render pass.
        explicit VulkanRenderPass(const VulkanDevice& device, const String& name, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments = { }, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding = std::nullopt, UInt32 secondaryCommandBuffers = 1u, UInt32 viewMask = 0b0000);

        /// @brief Creates and initializes a new Vulkan render pass instance.
        ///
        /// @param device The parent device instance.
        /// @param queue The command queue to execute the render pass on.
        /// @param renderTargets The render targets that are output by the render pass.
        /// @param inputAttachments The input attachments that are read by the render pass.
        /// @param inputAttachmentSamplerBinding The binding point for the input attachment sampler.
        /// @param secondaryCommandBuffers The number of command buffers that can be used for recording multi-threaded commands during the render pass.
        /// @param viewMask A mask that identifies the enabled view instances for this render pass.
        explicit VulkanRenderPass(const VulkanDevice& device, const VulkanQueue& queue, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments = { }, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding = std::nullopt, UInt32 secondaryCommandBuffers = 1u, UInt32 viewMask = 0b0000);

        /// @brief Creates and initializes a new Vulkan render pass instance.
        ///
        /// @param device The parent device instance.
        /// @param name The name of the render pass state resource.
        /// @param queue The command queue to execute the render pass on.
        /// @param renderTargets The render targets that are output by the render pass.
        /// @param inputAttachments The input attachments that are read by the render pass.
        /// @param inputAttachmentSamplerBinding The binding point for the input attachment sampler.
        /// @param secondaryCommandBuffers The number of command buffers that can be used for recording multi-threaded commands during the render pass.
        /// @param viewMask A mask that identifies the enabled view instances for this render pass.
        explicit VulkanRenderPass(const VulkanDevice& device, const String& name, const VulkanQueue& queue, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments = { }, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding = std::nullopt, UInt32 secondaryCommandBuffers = 1u, UInt32 viewMask = 0b0000);

    private:
        VulkanRenderPass(VulkanRenderPass&&) noexcept = delete;
        VulkanRenderPass(const VulkanRenderPass&) = delete;
        VulkanRenderPass& operator=(VulkanRenderPass&&) noexcept = delete;
        VulkanRenderPass& operator=(const VulkanRenderPass&) = delete;

    public:
        ~VulkanRenderPass() noexcept override;

    public:
        /// @brief Creates and initializes a new Vulkan render pass instance that executes on the default graphics queue.
        ///
        /// @param device The parent device instance.
        /// @param renderTargets The render targets that are output by the render pass.
        /// @param inputAttachments The input attachments that are read by the render pass.
        /// @param inputAttachmentSamplerBinding The binding point for the input attachment sampler.
        /// @param secondaryCommandBuffers The number of command buffers that can be used for recording multi-threaded commands during the render pass.
        /// @param viewMask A mask that identifies the enabled view instances for this render pass.
        /// @return A pointer to the newly created render pass instance.
        static inline SharedPtr<VulkanRenderPass> create(const VulkanDevice& device, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments = { }, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding = std::nullopt, UInt32 secondaryCommandBuffers = 1u, UInt32 viewMask = 0b0000) {
            return SharedObject::create<VulkanRenderPass>(device, renderTargets, inputAttachments, inputAttachmentSamplerBinding, secondaryCommandBuffers, viewMask);
        }

        /// @brief Creates and initializes a new Vulkan render pass instance that executes on the default graphics queue.
        ///
        /// @param device The parent device instance.
        /// @param name The name of the render pass state resource.
        /// @param renderTargets The render targets that are output by the render pass.
        /// @param inputAttachments The input attachments that are read by the render pass.
        /// @param inputAttachmentSamplerBinding The binding point for the input attachment sampler.
        /// @param secondaryCommandBuffers The number of command buffers that can be used for recording multi-threaded commands during the render pass.
        /// @param viewMask A mask that identifies the enabled view instances for this render pass.
        /// @return A pointer to the newly created render pass instance.
        static inline SharedPtr<VulkanRenderPass> create(const VulkanDevice& device, const String& name, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments = { }, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding = std::nullopt, UInt32 secondaryCommandBuffers = 1u, UInt32 viewMask = 0b0000) {
            return SharedObject::create<VulkanRenderPass>(device, name, renderTargets, inputAttachments, inputAttachmentSamplerBinding, secondaryCommandBuffers, viewMask);
        }

        /// @brief Creates and initializes a new Vulkan render pass instance.
        ///
        /// @param device The parent device instance.
        /// @param queue The command queue to execute the render pass on.
        /// @param renderTargets The render targets that are output by the render pass.
        /// @param inputAttachments The input attachments that are read by the render pass.
        /// @param inputAttachmentSamplerBinding The binding point for the input attachment sampler.
        /// @param secondaryCommandBuffers The number of command buffers that can be used for recording multi-threaded commands during the render pass.
        /// @param viewMask A mask that identifies the enabled view instances for this render pass.
        /// @return A pointer to the newly created render pass instance.
        static inline SharedPtr<VulkanRenderPass> create(const VulkanDevice& device, const VulkanQueue& queue, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments = { }, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding = std::nullopt, UInt32 secondaryCommandBuffers = 1u, UInt32 viewMask = 0b0000) {
            return SharedObject::create<VulkanRenderPass>(device, queue, renderTargets, inputAttachments, inputAttachmentSamplerBinding, secondaryCommandBuffers, viewMask);
        }

        /// @brief Creates and initializes a new Vulkan render pass instance.
        ///
        /// @param device The parent device instance.
        /// @param name The name of the render pass state resource.
        /// @param queue The command queue to execute the render pass on.
        /// @param renderTargets The render targets that are output by the render pass.
        /// @param inputAttachments The input attachments that are read by the render pass.
        /// @param inputAttachmentSamplerBinding The binding point for the input attachment sampler.
        /// @param secondaryCommandBuffers The number of command buffers that can be used for recording multi-threaded commands during the render pass.
        /// @param viewMask A mask that identifies the enabled view instances for this render pass.
        /// @return A pointer to the newly created render pass instance.
        static inline SharedPtr<VulkanRenderPass> create(const VulkanDevice& device, const String& name, const VulkanQueue& queue, Span<RenderTarget> renderTargets, Span<RenderPassDependency> inputAttachments = { }, Optional<DescriptorBindingPoint> inputAttachmentSamplerBinding = std::nullopt, UInt32 secondaryCommandBuffers = 1u, UInt32 viewMask = 0b0000) {
            return SharedObject::create<VulkanRenderPass>(device, name, queue, renderTargets, inputAttachments, inputAttachmentSamplerBinding, secondaryCommandBuffers, viewMask);
        }

    private:
        /// @brief Creates an uninitialized Vulkan render pass instance.
        ///
        /// @param device The parent device of the render pass.
        /// @param name The name of the render pass state resource.
        explicit VulkanRenderPass(const VulkanDevice& device, const String& name = "");

        /// @brief Creates an uninitialized Vulkan render pass instance.
        ///
        /// This factory is called by the @ref VulkanRenderPassBuilder in order to create a render pass instance without initializing it. The instance is only initialized after calling @ref
        /// VulkanRenderPassBuilder::go.
        ///
        /// @param device The parent device of the render pass.
        /// @param name The name of the render pass state resource.
        /// @return A pointer to the newly created render pass instance.
        static inline SharedPtr<VulkanRenderPass> create(const VulkanDevice& device, const String& name = "") {
            return SharedObject::create<VulkanRenderPass>(device, name);
        }

        // RenderPass interface.
    public:
        /// @brief Returns a reference of the device that provides this queue.
        ///
        /// @return A reference of the queue's parent device.
        const VulkanDevice& device() const noexcept /*override*/;

        /// @copydoc RenderPass::activeFrameBuffer
        SharedPtr<const VulkanFrameBuffer> activeFrameBuffer() const noexcept override;

        /// @copydoc IRenderPass::activeFrameBufferView
        SharedPtr<const IFrameBufferView> activeFrameBufferView() const noexcept override;

        /// @copydoc RenderPass::commandQueue
        const VulkanQueue& commandQueue() const noexcept override;

        /// @copydoc RenderPass::commandBuffers
        Enumerable<SharedPtr<const VulkanCommandBuffer>> commandBuffers() const override;

        /// @copydoc RenderPass::commandBuffer
        SharedPtr<const VulkanCommandBuffer> commandBuffer(UInt32 index) const override;

        /// @copydoc IRenderPass::secondaryCommandBuffers
        UInt32 secondaryCommandBuffers() const noexcept override;

        /// @copydoc IRenderPass::renderTargets
        const Array<RenderTarget>& renderTargets() const noexcept override;

        /// @copydoc IRenderPass::renderTarget
        const RenderTarget& renderTarget(UInt32 location) const override;

        /// @copydoc IRenderPass::hasPresentTarget
        bool hasPresentTarget() const noexcept override;

        /// @copydoc IRenderPass::inputAttachments
        const Array<RenderPassDependency>& inputAttachments() const noexcept override;

        /// @copydoc IRenderPass::inputAttachment
        const RenderPassDependency& inputAttachment(UInt32 location) const override;
        
        /// @copydoc IRenderPass::inputAttachmentSamplerBinding
        const Optional<DescriptorBindingPoint>& inputAttachmentSamplerBinding() const noexcept override;

        /// @copydoc IRenderPass::begin(const IFrameBuffer&, SharedPtr<const IFrameBufferView>)
        void begin(const VulkanFrameBuffer& frameBuffer, SharedPtr<const IFrameBufferView> view = nullptr) const override;

        /// @copydoc IRenderPass::begin(const IFrameBuffer&, const ICommandBuffer&, SharedPtr<const IFrameBufferView>)
        void begin(const VulkanFrameBuffer& frameBuffer, const VulkanCommandBuffer& commandBuffer, SharedPtr<const IFrameBufferView> view = nullptr) const override;

        /// @copydoc IRenderPass::end
        UInt64 end() const override;

        /// @copydoc IRenderPass::viewMask
        UInt32 viewMask() const noexcept override;
    };

    /// @brief Implements a Vulkan swap chain.
    class LITEFX_VULKAN_API VulkanSwapChain final : public SwapChain<IVulkanImage> {
        LITEFX_IMPLEMENTATION(VulkanSwapChainImpl);
        friend class VulkanImage;
        friend class VulkanDevice;

    public:
        using base_type = SwapChain<IVulkanImage>;

    private:
        /// @brief Initializes a Vulkan swap chain.
        ///
        /// @param device The device that owns the swap chain.
        /// @param format The initial surface format.
        /// @param renderArea The initial size of the render area.
        /// @param buffers The initial number of buffers.
        /// @param enableVsync `true` if vertical synchronization should be used, otherwise `false`.
        explicit VulkanSwapChain(const VulkanDevice& device, Format surfaceFormat = Format::B8G8R8A8_SRGB, const Size2d& renderArea = { 800, 600 }, UInt32 buffers = 3, bool enableVsync = false); // NOLINT(cppcoreguidelines-avoid-magic-numbers)

    public:
        VulkanSwapChain(VulkanSwapChain&&) noexcept = delete;
        VulkanSwapChain(const VulkanSwapChain&) = delete;
        VulkanSwapChain& operator=(VulkanSwapChain&&) noexcept = delete;
        VulkanSwapChain& operator=(const VulkanSwapChain&) = delete;
        ~VulkanSwapChain() noexcept override;

        // Vulkan Swap Chain interface.
    public:
        /// @brief Returns the query pool for the current frame.
        ///
        /// @return A reference of the query pool for the current frame.
        const VkQueryPool& timestampQueryPool() const noexcept;

        // SwapChain interface.
    public:
        /// @copydoc ISwapChain::timingEvents
        const Array<SharedPtr<const TimingEvent>>& timingEvents() const override;

        /// @copydoc ISwapChain::timingEvent
        SharedPtr<const TimingEvent> timingEvent(UInt32 queryId) const override;

        /// @copydoc ISwapChain::readTimingEvent
        UInt64 readTimingEvent(SharedPtr<const TimingEvent> timingEvent) const override;

        /// @copydoc ISwapChain::resolveQueryId
        UInt32 resolveQueryId(SharedPtr<const TimingEvent> timingEvent) const override;

        /// @copydoc ISwapChain::device
        const IGraphicsDevice& device() const override;

        /// @copydoc ISwapChain::surfaceFormat
        Format surfaceFormat() const noexcept override;

        /// @copydoc ISwapChain::buffers
        UInt32 buffers() const noexcept override;

        /// @copydoc ISwapChain::renderArea
        const Size2d& renderArea() const noexcept override;

        /// @copydoc ISwapChain::verticalSynchronization
        bool verticalSynchronization() const noexcept override;

        /// @copydoc ISwapChain::image(UInt32) const
        IVulkanImage* image(UInt32 backBuffer) const override;

        /// @copydoc ISwapChain::image() const
        const IVulkanImage& image() const noexcept override;

        /// @copydoc SwapChain::images
        const Array<SharedPtr<IVulkanImage>>& images() const noexcept override;

        /// @copydoc ISwapChain::present
        void present(UInt64 fence) const override;

    public:
        /// @copydoc ISwapChain::getSurfaceFormats
        Enumerable<Format> getSurfaceFormats() const override;

        /// @copydoc ISwapChain::addTimingEvent
        void addTimingEvent(SharedPtr<const TimingEvent> timingEvent) override;

        /// @copydoc ISwapChain::reset
        void reset(Format surfaceFormat, const Size2d& renderArea, UInt32 buffers, bool enableVsync = false) override;

        /// @copydoc ISwapChain::swapBackBuffer
        [[nodiscard]] UInt32 swapBackBuffer() const override;
    };

    /// @brief A graphics factory that produces objects for a @ref VulkanDevice.
    ///
    /// Internally this factory implementation is based on [Vulkan Memory Allocator](https://gpuopen.com/vulkan-memory-allocator/).
    class LITEFX_VULKAN_API VulkanGraphicsFactory final : public GraphicsFactory<VulkanDescriptorLayout, IVulkanBuffer, IVulkanVertexBuffer, IVulkanIndexBuffer, IVulkanImage, IVulkanSampler, VulkanBottomLevelAccelerationStructure, VulkanTopLevelAccelerationStructure> {
        LITEFX_IMPLEMENTATION(VulkanGraphicsFactoryImpl);
        friend class VulkanDevice;
        friend struct SharedObject::Allocator<VulkanGraphicsFactory>;

    public:
        using base_type = GraphicsFactory<VulkanDescriptorLayout, IVulkanBuffer, IVulkanVertexBuffer, IVulkanIndexBuffer, IVulkanImage, IVulkanSampler, VulkanBottomLevelAccelerationStructure, VulkanTopLevelAccelerationStructure>;
        using base_type::createBuffer;
        using base_type::tryCreateBuffer;
        using base_type::createVertexBuffer;
        using base_type::tryCreateVertexBuffer;
        using base_type::createIndexBuffer;
        using base_type::tryCreateIndexBuffer;
        using base_type::createTexture;
        using base_type::tryCreateTexture;
        using base_type::createTextures;
        using base_type::createSampler;
        using base_type::createSamplers;
        using base_type::allocate;

    private:
        /// @brief Creates a new graphics factory.
        ///
        /// @param device The device the factory should produce objects for.
        explicit VulkanGraphicsFactory(const VulkanDevice& device);

    private:
        VulkanGraphicsFactory(VulkanGraphicsFactory&&) noexcept = delete;
        VulkanGraphicsFactory(const VulkanGraphicsFactory&) = delete;
        VulkanGraphicsFactory& operator=(VulkanGraphicsFactory&&) noexcept = delete;
        VulkanGraphicsFactory& operator=(const VulkanGraphicsFactory&) = delete;

    public:
        ~VulkanGraphicsFactory() noexcept override;

    private:
        /// @brief Creates a new graphics factory.
        ///
        /// @param device The device the factory should produce objects for.
        static inline SharedPtr<VulkanGraphicsFactory> create(const VulkanDevice& device) {
            return SharedObject::create<VulkanGraphicsFactory>(device);
        }

        /// @brief Creates a descriptor heap.
        ///
        /// @param heapSize The size of the descriptor heap buffer in bytes.
        /// @return A buffer that provides memory for the descriptor heap.
        SharedPtr<IVulkanBuffer> createDescriptorHeap(size_t heapSize) const;

        /// @brief Creates a descriptor heap.
        ///
        /// @param name The name of the descriptor heap.
        /// @param heapSize The size of the descriptor heap buffer in bytes.
        /// @return A buffer that provides memory for the descriptor heap.
        SharedPtr<IVulkanBuffer> createDescriptorHeap(const String& name, size_t heapSize) const;

    public:
        /// @copydoc IGraphicsFactory::createAllocator
        [[nodiscard]] VirtualAllocator createAllocator(UInt64 overallMemory, AllocationAlgorithm algorithm = AllocationAlgorithm::Default) const override;

        /// @copydoc IGraphicsFactory::beginDefragmentation
        void beginDefragmentation(const ICommandQueue& queue, DefragmentationStrategy strategy = DefragmentationStrategy::Balanced, UInt64 maxBytesToMove = 0u, UInt32 maxAllocationsToMove = 0u) const override;

        /// @copydoc IGraphicsFactory::beginDefragmentationPass
        UInt64 beginDefragmentationPass() const override;

        /// @copydoc IGraphicsFactory::endDefragmentationPass
        bool endDefragmentationPass() const override;

        /// @copydoc IGraphicsFactory::allocate(Enumerable<const ResourceAllocationInfo&>, AllocationBehavior, bool) const
        Generator<ResourceAllocationResult> allocate(Enumerable<const ResourceAllocationInfo&> allocationInfos, AllocationBehavior allocationBehavior = AllocationBehavior::Default, bool alias = false) const override;

        /// @copydoc IGraphicsFactory::canAlias
        bool canAlias(Enumerable<const ResourceAllocationInfo&> allocationInfos) const override;

        /// @copydoc GraphicsFactory::createBuffer(BufferType, ResourceHeap, size_t, UInt32, ResourceUsage, AllocationBehavior) const
        SharedPtr<IVulkanBuffer> createBuffer(BufferType type, ResourceHeap heap, size_t elementSize, UInt32 elements = 1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::createBuffer(const String&, BufferType, ResourceHeap, size_t, UInt32, ResourceUsage, AllocationBehavior) const
        SharedPtr<IVulkanBuffer> createBuffer(const String& name, BufferType type, ResourceHeap heap, size_t elementSize, UInt32 elements = 1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::createVertexBuffer(const vertex_buffer_layout_type&, ResourceHeap, UInt32, ResourceUsage, AllocationBehavior) const
        SharedPtr<IVulkanVertexBuffer> createVertexBuffer(const VulkanVertexBufferLayout& layout, ResourceHeap heap, UInt32 elements = 1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::createVertexBuffer(const String&, const vertex_buffer_layout_type&, ResourceHeap, UInt32, ResourceUsage, AllocationBehavior) const
        SharedPtr<IVulkanVertexBuffer> createVertexBuffer(const String& name, const VulkanVertexBufferLayout& layout, ResourceHeap heap, UInt32 elements = 1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::createIndexBuffer(const index_buffer_layout_type&, ResourceHeap, UInt32, ResourceUsage, AllocationBehavior) const
        SharedPtr<IVulkanIndexBuffer> createIndexBuffer(const VulkanIndexBufferLayout& layout, ResourceHeap heap, UInt32 elements, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::createIndexBuffer(const String&, const index_buffer_layout_type&, ResourceHeap, UInt32, ResourceUsage, AllocationBehavior) const
        SharedPtr<IVulkanIndexBuffer> createIndexBuffer(const String& name, const VulkanIndexBufferLayout& layout, ResourceHeap heap, UInt32 elements, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::createTexture(Format, const Size3d&, ImageDimensions, UInt32, UInt32, MultiSamplingLevel, ResourceUsage, AllocationBehavior) const
        SharedPtr<IVulkanImage> createTexture(Format format, const Size3d& size, ImageDimensions dimension = ImageDimensions::DIM_2, UInt32 levels = 1, UInt32 layers = 1, MultiSamplingLevel samples = MultiSamplingLevel::x1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::createTexture(const String&, Format, const Size3d&, ImageDimensions, UInt32, UInt32, MultiSamplingLevel, ResourceUsage, AllocationBehavior) const
        SharedPtr<IVulkanImage> createTexture(const String& name, Format format, const Size3d& size, ImageDimensions dimension = ImageDimensions::DIM_2, UInt32 levels = 1, UInt32 layers = 1, MultiSamplingLevel samples = MultiSamplingLevel::x1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::tryCreateBuffer(SharedPtr<TBuffer>&, BufferType, ResourceHeap, size_t, UInt32, ResourceUsage, AllocationBehavior) const
        bool tryCreateBuffer(SharedPtr<IVulkanBuffer>& buffer, BufferType type, ResourceHeap heap, size_t elementSize, UInt32 elements = 1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::tryCreateBuffer(SharedPtr<TBuffer>&, const String&, BufferType, ResourceHeap, size_t, UInt32, ResourceUsage, AllocationBehavior) const
        bool tryCreateBuffer(SharedPtr<IVulkanBuffer>& buffer, const String& name, BufferType type, ResourceHeap heap, size_t elementSize, UInt32 elements = 1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::tryCreateVertexBuffer(SharedPtr<TVertexBuffer>&, const vertex_buffer_layout_type&, ResourceHeap, UInt32, ResourceUsage, AllocationBehavior) const
        bool tryCreateVertexBuffer(SharedPtr<IVulkanVertexBuffer>& buffer, const VulkanVertexBufferLayout& layout, ResourceHeap heap, UInt32 elements = 1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::tryCreateVertexBuffer(SharedPtr<TVertexBuffer>&, const String&, const vertex_buffer_layout_type&, ResourceHeap, UInt32, ResourceUsage, AllocationBehavior) const
        bool tryCreateVertexBuffer(SharedPtr<IVulkanVertexBuffer>& buffer, const String& name, const VulkanVertexBufferLayout& layout, ResourceHeap heap, UInt32 elements = 1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::tryCreateIndexBuffer(SharedPtr<TIndexBuffer>&, const index_buffer_layout_type&, ResourceHeap, UInt32, ResourceUsage, AllocationBehavior) const
        bool tryCreateIndexBuffer(SharedPtr<IVulkanIndexBuffer>& buffer, const VulkanIndexBufferLayout& layout, ResourceHeap heap, UInt32 elements, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::tryCreateIndexBuffer(SharedPtr<TIndexBuffer>&, const String&, const index_buffer_layout_type&, ResourceHeap, UInt32, ResourceUsage, AllocationBehavior) const
        bool tryCreateIndexBuffer(SharedPtr<IVulkanIndexBuffer>& buffer, const String& name, const VulkanIndexBufferLayout& layout, ResourceHeap heap, UInt32 elements, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::tryCreateTexture(SharedPtr<TImage>&, Format, const Size3d&, ImageDimensions, UInt32, UInt32, MultiSamplingLevel, ResourceUsage, AllocationBehavior) const
        bool tryCreateTexture(SharedPtr<IVulkanImage>& image, Format format, const Size3d& size, ImageDimensions dimension = ImageDimensions::DIM_2, UInt32 levels = 1, UInt32 layers = 1, MultiSamplingLevel samples = MultiSamplingLevel::x1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::tryCreateTexture(SharedPtr<TImage>&, const String&, Format, const Size3d&, ImageDimensions, UInt32, UInt32, MultiSamplingLevel, ResourceUsage, AllocationBehavior) const
        bool tryCreateTexture(SharedPtr<IVulkanImage>& image, const String& name, Format format, const Size3d& size, ImageDimensions dimension = ImageDimensions::DIM_2, UInt32 levels = 1, UInt32 layers = 1, MultiSamplingLevel samples = MultiSamplingLevel::x1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::createTextures
        Generator<SharedPtr<IVulkanImage>> createTextures(Format format, const Size3d& size, ImageDimensions dimension = ImageDimensions::DIM_2, UInt32 levels = 1, UInt32 layers = 1, MultiSamplingLevel samples = MultiSamplingLevel::x1, ResourceUsage usage = ResourceUsage::Default, AllocationBehavior allocationBehavior = AllocationBehavior::Default) const override;

        /// @copydoc GraphicsFactory::createSampler(FilterMode, FilterMode, BorderMode, BorderMode, BorderMode, MipMapMode, Float, Float, Float, Float) const
        SharedPtr<IVulkanSampler> createSampler(FilterMode magFilter = FilterMode::Nearest, FilterMode minFilter = FilterMode::Nearest, BorderMode borderU = BorderMode::Repeat, BorderMode borderV = BorderMode::Repeat, BorderMode borderW = BorderMode::Repeat, MipMapMode mipMapMode = MipMapMode::Nearest, Float mipMapBias = 0.f, Float maxLod = std::numeric_limits<Float>::max(), Float minLod = 0.f, Float anisotropy = 0.f) const override;

        /// @copydoc GraphicsFactory::createSampler(const String&, FilterMode, FilterMode, BorderMode, BorderMode, BorderMode, MipMapMode, Float, Float, Float, Float) const
        SharedPtr<IVulkanSampler> createSampler(const String& name, FilterMode magFilter = FilterMode::Nearest, FilterMode minFilter = FilterMode::Nearest, BorderMode borderU = BorderMode::Repeat, BorderMode borderV = BorderMode::Repeat, BorderMode borderW = BorderMode::Repeat, MipMapMode mipMapMode = MipMapMode::Nearest, Float mipMapBias = 0.f, Float maxLod = std::numeric_limits<Float>::max(), Float minLod = 0.f, Float anisotropy = 0.f) const override;

        /// @copydoc GraphicsFactory::createSamplers
        Generator<SharedPtr<IVulkanSampler>> createSamplers(FilterMode magFilter = FilterMode::Nearest, FilterMode minFilter = FilterMode::Nearest, BorderMode borderU = BorderMode::Repeat, BorderMode borderV = BorderMode::Repeat, BorderMode borderW = BorderMode::Repeat, MipMapMode mipMapMode = MipMapMode::Nearest, Float mipMapBias = 0.f, Float maxLod = std::numeric_limits<Float>::max(), Float minLod = 0.f, Float anisotropy = 0.f) const override;

        /// @copydoc GraphicsFactory::createBottomLevelAccelerationStructure(StringView, AccelerationStructureFlags) const
        UniquePtr<VulkanBottomLevelAccelerationStructure> createBottomLevelAccelerationStructure(StringView name, AccelerationStructureFlags flags = AccelerationStructureFlags::None) const override;

        /// @copydoc GraphicsFactory::createTopLevelAccelerationStructure(StringView, AccelerationStructureFlags) const
        UniquePtr<VulkanTopLevelAccelerationStructure> createTopLevelAccelerationStructure(StringView name, AccelerationStructureFlags flags = AccelerationStructureFlags::None) const override;

        /// @copydoc IGraphicsFactory::supportsResizableBaseAddressRegister
        bool supportsResizableBaseAddressRegister() const noexcept override;

        /// @copydoc IGraphicsFactory::memoryStatistics
        Array<MemoryHeapStatistics> memoryStatistics() const override;

        /// @copydoc IGraphicsFactory::detailedMemoryStatistics
        DetailedMemoryStatistics detailedMemoryStatistics() const override;
    };

    /// @brief Implements a Vulkan graphics device.
    class LITEFX_VULKAN_API VulkanDevice final : public GraphicsDevice<VulkanGraphicsFactory, VulkanSurface, VulkanGraphicsAdapter, VulkanSwapChain, VulkanQueue, VulkanRenderPass, VulkanDescriptorRange, VulkanRenderPipeline, VulkanComputePipeline, VulkanRayTracingPipeline, VulkanBarrier>, public Resource<VkDevice> {
        LITEFX_IMPLEMENTATION(VulkanDeviceImpl);
        friend struct SharedObject::Allocator<VulkanDevice>;
        friend class VulkanBackend;
        friend class VulkanDescriptorSet;
        friend class VulkanDescriptorRange;
        friend class VulkanQueue;
        friend class VulkanSwapChain;

    public:
        /// @brief The default size for the global resource descriptor heap. Matches the required maximum in D3D12.
        static constexpr UInt32 DEFAULT_RESOURCE_HEAP_SIZE = 1'000'000;

        /// @brief The default size for the global sampler descriptor heap. Matches the required maximum in D3D12.
        static constexpr UInt32 DEFAULT_SAMPLER_HEAP_SIZE = 2048;

    private:
        /// @brief Creates a new device instance.
        ///
        /// @param backend The backend from which the device is created.
        /// @param adapter The adapter the device uses for drawing.
        /// @param surface The surface, the device should draw to.
        /// @param features The features that should be supported by this device.
        /// @param extensions The required extensions the device gets initialized with.
        /// @param globalResourceHeapSize The number of descriptors in the global resource descriptor heap.
        /// @param globalSamplerHeapSize The number of descriptors in the global sampler descriptor heap.
        explicit VulkanDevice(const VulkanBackend& backend, const VulkanGraphicsAdapter& adapter, UniquePtr<VulkanSurface>&& surface, GraphicsDeviceFeatures features = { }, Span<String> extensions = { }, UInt32 globalResourceHeapSize = DEFAULT_RESOURCE_HEAP_SIZE, UInt32 globalSamplerHeapSize = DEFAULT_SAMPLER_HEAP_SIZE);

    private:
        VulkanDevice(VulkanDevice&&) noexcept = delete;
        VulkanDevice(const VulkanDevice&) = delete;
        VulkanDevice& operator=(VulkanDevice&&) noexcept = delete;
        VulkanDevice& operator=(const VulkanDevice&) = delete;

    public:
        ~VulkanDevice() noexcept override;

        // Factory methods.
    public:
        /// @brief Initializes the device instance.
        ///
        /// Providing an extension chain using @p deviceExtensionObjects allows to customize which extensions to load and enable. User-defined extensions provided this way will be picked up and patched with the
        /// required settings accordingly. Settings enabled by the user will not be disabled this way, with the exception of features that are controlled by the @p features property.
        ///
        /// @param backend The backend from which the device is created.
        /// @param adapter The adapter the device uses for drawing.
        /// @param surface The surface, the device should draw to.
        /// @param features The features that should be supported by this device.
        /// @param extensions The required extensions the device gets initialized with.
        /// @param deviceExtensionObjects A pointer to additional extension objects (such as device features) that are stored in the devices's `pNext` chain during device creation.
        /// @return A shared pointer to the new device instance.
        static inline SharedPtr<VulkanDevice> create(const VulkanBackend& backend, const VulkanGraphicsAdapter& adapter, UniquePtr<VulkanSurface>&& surface, GraphicsDeviceFeatures features = { }, Span<String> extensions = { }, void* deviceExtensionObjects = nullptr) {
            return SharedObject::create<VulkanDevice>(backend, adapter, std::move(surface), features, extensions)->initialize(Format::B8G8R8A8_SRGB, { 800, 600 }, 3, false, features, deviceExtensionObjects); // NOLINT(cppcoreguidelines-avoid-magic-numbers)
        }

        /// @brief Initializes the device instance.
        ///
        /// Providing an extension chain using @p deviceExtensionObjects allows to customize which extensions to load and enable. User-defined extensions provided this way will be picked up and patched with the
        /// required settings accordingly. Settings enabled by the user will not be disabled this way, with the exception of features that are controlled by the @p features property.
        ///
        /// @param backend The backend from which the device is created.
        /// @param adapter The adapter the device uses for drawing.
        /// @param surface The surface, the device should draw to.
        /// @param format The initial surface format, device uses for drawing.
        /// @param renderArea The initial size of the render area.
        /// @param backBuffers The initial number of back buffers.
        /// @param enableVsync The initial setting for vertical synchronization.
        /// @param features The features that should be supported by this device.
        /// @param extensions The required extensions the device gets initialized with.
        /// @param deviceExtensionObjects A pointer to additional extension objects (such as device features) that are stored in the devices's `pNext` chain during device creation.
        /// @param globalResourceHeapSize The number of descriptors in the global resource descriptor heap.
        /// @param globalSamplerHeapSize The number of descriptors in the global sampler descriptor heap.
        /// @return A shared pointer to the new device instance.
        static inline SharedPtr<VulkanDevice> create(const VulkanBackend& backend, const VulkanGraphicsAdapter& adapter, UniquePtr<VulkanSurface>&& surface, Format format, const Size2d& renderArea, UInt32 backBuffers, bool enableVsync = false, GraphicsDeviceFeatures features = { }, Span<String> extensions = { }, void* deviceExtensionObjects = nullptr, UInt32 globalResourceHeapSize = DEFAULT_RESOURCE_HEAP_SIZE, UInt32 globalSamplerHeapSize = DEFAULT_SAMPLER_HEAP_SIZE) {
            return SharedObject::create<VulkanDevice>(backend, adapter, std::move(surface), features, extensions, globalResourceHeapSize, globalSamplerHeapSize)->initialize(format, renderArea, backBuffers, enableVsync, features, deviceExtensionObjects);
        }

    private:
        /// @brief Initializes the resources owned by the device.
        ///
        /// @param format The initial surface format, device uses for drawing.
        /// @param renderArea The initial size of the render area.
        /// @param backBuffers The initial number of back buffers.
        /// @param enableVsync The initial setting for vertical synchronization.
        /// @param features The features that should be supported by this device.
        /// @param deviceExtensionObjects A pointer to additional extension objects (such as device features) that are stored in the devices's `pNext` chain during device creation.
        /// @return A shared pointer to the current device instance.
        SharedPtr<VulkanDevice> initialize(Format format, const Size2d& renderArea, UInt32 backBuffers, bool enableVsync = false, GraphicsDeviceFeatures features = { }, void* deviceExtensionObjects = nullptr);

        /// @brief Releases the device state to prepare it for destruction.
        void release() noexcept;

        // Vulkan Device interface.
    private:
        /// @brief Sets the debug name for an object.
        ///
        /// This function sets the debug name for an object to make it easier to identify when using an external debugger. This function will do nothing in release mode or if the device extension
        /// VK_EXT_debug_marker is not available.
        ///
        /// @param objectType The type of the object.
        /// @param objectHandle The handle of the object casted to an integer.
        /// @param name The debug name of the object.
        void setDebugName(VkObjectType objectType, UInt64 objectHandle, StringView name) const;

        void releaseGlobalDescriptors(DescriptorHeapAllocation&& allocation) const;

        std::mutex& queueMutex(UInt32 queueFamily, UInt32 queueId) const;

    public:
        /// @brief Returns the array that stores the extensions that were used to initialize the device.
        ///
        /// @return A reference to the array that stores the extensions that were used to initialize the device.
        Span<const String> enabledExtensions() const noexcept;

        /// @brief Sets the debug name for an object.
        ///
        /// This function sets the debug name for an object to make it easier to identify when using an external debugger. This function will do nothing in release mode or if the device extension
        /// VK_EXT_debug_marker is not available.
        ///
        /// @tparam THandle The type of the handle. Must be a Vulkan handle type.
        /// @param objectHandle The handle of the object casted to an integer.
        /// @param objectType The type of the object.
        /// @param name The debug name of the object.
        template <typename THandle>
        inline void setDebugName(THandle objectHandle, VkObjectType objectType, StringView name) const {
            this->setDebugName(objectType, Vk::handleAddress(objectHandle), name); // NOLINT(cppcoreguidelines-pro-type-reinterpret-cast)
        }

        /// @brief Returns the indices of all queue families with support for @p type.
        ///
        /// @param type The type of workload that must be supported by the family in order for it to be returned. Specifying @ref QueueType::None will return all available queue families.
        /// @return The indices of the queue families that support queue workloads specified by @p type.
        Enumerable<UInt32> queueFamilyIndices(QueueType type = QueueType::None) const;

        /// @brief Resolves the binary size for a descriptor of @p type.
        ///
        /// @param type The type of the descriptor.
        /// @return The size of the descriptor.
        UInt32 descriptorSize(DescriptorType type) const;

        /// @brief Returns the width required for a descriptor on @p heapType.
        /// 
        /// @param heapType The heap type to query.
        /// @return The stride between individual descriptors on the heap.
        UInt32 descriptorStride(DescriptorHeapType heapType) const;

        /// @brief Returns the maximum push data size supported by the device.
        UInt32 maxPushDataSize() const noexcept;

        /// @brief Writes host descriptor data into the global @p heapType heap, starting at @p targetIndex.
        /// 
        /// @param heapType The descriptor heap to write to.
        /// @param targetIndex The index of the first element in the heap to write.
        /// @param descriptors The descriptors to write.
        void writeGlobalDescriptorHeap(DescriptorHeapType heapType, UInt32 targetIndex, Span<const Byte> descriptors) const;

        // GraphicsDevice interface.
    private:
        /// @copydoc GraphicsDevice::copyDescriptors
        void copyDescriptors(const VulkanDescriptorSet& descriptorSet, DescriptorHeapType heap, UInt32 targetIndex, UInt32 sourceIndex, UInt32 descriptors) const override;
        
        /// @copydoc GraphicsDevice::bindDescriptors
        void bindDescriptors(const VulkanCommandBuffer& commandBuffer, const VulkanPipelineState& pipeline, const VulkanDescriptorSet& descriptorSet, DescriptorHeapType heap, UInt32 baseIndex) const override;

    public:
        /// @copydoc IGraphicsDevice::state
        DeviceState& state() const noexcept override;

        /// @copydoc GraphicsDevice::swapChain() const
        const VulkanSwapChain& swapChain() const noexcept override;

        /// @copydoc GraphicsDevice::swapChain() const
        VulkanSwapChain& swapChain() noexcept override;

        /// @copydoc GraphicsDevice::surface
        const VulkanSurface& surface() const noexcept override;

        /// @copydoc GraphicsDevice::adapter
        const VulkanGraphicsAdapter& adapter() const noexcept override;

        /// @copydoc GraphicsDevice::factory
        const VulkanGraphicsFactory& factory() const noexcept override;

        /// @copydoc IGraphicsDevice::supportsTexelBufferFormat 
        bool supportsTexelBufferFormat(Format format, bool writable) const override;

        /// @copydoc IGraphicsDevice::supportsStorageImageFormat 
        bool supportsStorageImageFormat(Format format) const override;

        /// @copydoc GraphicsDevice::defaultQueue
        const VulkanQueue& defaultQueue(QueueType type) const override;

        /// @copydoc GraphicsDevice::createQueue
        SharedPtr<const VulkanQueue> createQueue(QueueType type, QueuePriority priority = QueuePriority::Normal) override;

        /// @copydoc GraphicsDevice::makeBarrier
        [[nodiscard]] UniquePtr<VulkanBarrier> makeBarrier(PipelineStage syncBefore, PipelineStage syncAfter) const override;

        /// @copydoc GraphicsDevice::makeFrameBuffer(StringView, const Size2d&, UInt32) const
        [[nodiscard]] SharedPtr<VulkanFrameBuffer> makeFrameBuffer(StringView name, const Size2d& renderArea, UInt32 layers = 1u) const override;

        /// @copydoc GraphicsDevice::makeFrameBuffer(StringView, const Size2d&, frame_buffer_type::allocation_callback_type, UInt32) const
        [[nodiscard]] SharedPtr<VulkanFrameBuffer> makeFrameBuffer(StringView name, const Size2d& renderArea, VulkanFrameBuffer::allocation_callback_type allocationCallback, UInt32 layers = 1u) const override;

        /// @copydoc IGraphicsDevice::maximumMultiSamplingLevel
        MultiSamplingLevel maximumMultiSamplingLevel(Format format) const override;

        /// @copydoc IGraphicsDevice::ticksPerMillisecond
        double ticksPerMillisecond() const noexcept override;

        /// @copydoc IGraphicsDevice::wait
        void wait() const override;

        /// @copydoc GraphicsDevice::computeAccelerationStructureSizes(const bottom_level_acceleration_structure_type&, UInt64&, UInt64&, bool) const
        void computeAccelerationStructureSizes(const VulkanBottomLevelAccelerationStructure& blas, UInt64& bufferSize, UInt64& scratchSize, bool forUpdate = false) const override;

        /// @copydoc GraphicsDevice::computeAccelerationStructureSizes(const top_level_acceleration_structure_type&, UInt64&, UInt64&, bool) const
        void computeAccelerationStructureSizes(const VulkanTopLevelAccelerationStructure& tlas, UInt64& bufferSize, UInt64& scratchSize, bool forUpdate = false) const override;

        /// @copydoc IGraphicsDevice::descriptorHeaps
        const GlobalDescriptorHeaps& descriptorHeaps() const noexcept override;

        /// @copydoc GraphicsDevice::allocateGlobalDescriptors(const IDescriptorSet&, DescriptorHeapType)
        [[nodiscard]] DescriptorHeapAllocation allocateGlobalDescriptors(const VulkanDescriptorSet& descriptorSet, DescriptorHeapType heapType) const override;

        /// @copydoc GraphicsDevice::allocateGlobalDescriptors(DescriptorHeapType, UInt32)
        [[nodiscard]] UniquePtr<VulkanDescriptorRange> allocateGlobalDescriptors(DescriptorHeapType heapType, UInt32 descriptors) const override;

        /// @copydoc GraphicsDevice::bindGlobalDescriptorHeaps
        void bindGlobalDescriptorHeaps(const VulkanCommandBuffer& commandBuffer) const override;

#if defined(LITEFX_BUILD_DEFINE_BUILDERS)
    public:
        /// @copydoc GraphicsDevice::buildRenderPass(UInt32) const
        [[nodiscard]] VulkanRenderPassBuilder buildRenderPass(UInt32 commandBuffers = 1) const override;

        /// @copydoc GraphicsDevice::buildRenderPass(const String&, UInt32) const
        [[nodiscard]] VulkanRenderPassBuilder buildRenderPass(const String& name, UInt32 commandBuffers = 1) const override;

        ///// <inheritdoc cref="GraphicsDevice::buildRenderPipeline(const String&) const" />
        //[[nodiscard]] VulkanRenderPipelineBuilder buildRenderPipeline(const String& name) const override;

        /// @copydoc GraphicsDevice::buildRenderPipeline
        [[nodiscard]] VulkanRenderPipelineBuilder buildRenderPipeline(const VulkanRenderPass& renderPass, const String& name) const override;

        /// @copydoc GraphicsDevice::buildComputePipeline
        [[nodiscard]] VulkanComputePipelineBuilder buildComputePipeline(const String& name) const override;

        /// @copydoc GraphicsDevice::buildRayTracingPipeline(ShaderRecordCollection&&) const
        [[nodiscard]] VulkanRayTracingPipelineBuilder buildRayTracingPipeline(ShaderRecordCollection&& shaderRecords) const override;

        /// @copydoc GraphicsDevice::buildRayTracingPipeline(const String&, ShaderRecordCollection&&) const
        [[nodiscard]] VulkanRayTracingPipelineBuilder buildRayTracingPipeline(const String& name, ShaderRecordCollection&& shaderRecords) const override;
        
        /// @copydoc GraphicsDevice::buildPipelineLayout
        [[nodiscard]] VulkanPipelineLayoutBuilder buildPipelineLayout() const override;

        /// @copydoc GraphicsDevice::buildInputAssembler
        [[nodiscard]] VulkanInputAssemblerBuilder buildInputAssembler() const override;

        /// @copydoc GraphicsDevice::buildRasterizer
        [[nodiscard]] VulkanRasterizerBuilder buildRasterizer() const override;

        /// @copydoc GraphicsDevice::buildShaderProgram
        [[nodiscard]] VulkanShaderProgramBuilder buildShaderProgram() const override;

        /// @copydoc GraphicsDevice::buildBarrier
        [[nodiscard]] VulkanBarrierBuilder buildBarrier() const override;
#endif // defined(LITEFX_BUILD_DEFINE_BUILDERS)
    };

    /// @brief Defines a rendering backend that creates a Vulkan device.
    class LITEFX_VULKAN_API VulkanBackend final : public RenderBackend<VulkanDevice>, public Resource<VkInstance> {
        LITEFX_IMPLEMENTATION(VulkanBackendImpl);

    public:
        /// @brief Initializes a new vulkan rendering backend.
        ///
        /// @param app An instance of the app that owns the backend.
        /// @param extensions A set of instance extensions to enable on the backend instance.
        /// @param validationLayers A set of validation layers to enable on the rendering backend.
        /// @param instanceExtensionObjects A pointer to additional extension objects that are stored in the instance's `pNext` chain during instance creation.
        explicit VulkanBackend(const App& app, const Span<String> extensions = { }, const Span<String> validationLayers = { }, void* instanceExtensionObjects = nullptr);

        VulkanBackend(VulkanBackend&&) noexcept;
        VulkanBackend(const VulkanBackend&) = delete;
        VulkanBackend& operator=(VulkanBackend&&) noexcept;
        VulkanBackend& operator=(const VulkanBackend&) = delete;
        ~VulkanBackend() noexcept override;

    public:
        /// @brief Returns the validation layers that are enabled on the backend.
        ///
        /// @return An array of validation layers that are enabled on the backend.
        Span<const String> getEnabledValidationLayers() const noexcept;

#ifdef VK_USE_PLATFORM_WIN32_KHR
        /// @brief Creates a surface on a window handle.
        ///
        /// @param hwnd The window handle on which the surface should be created.
        /// @return The instance of the created surface.
        UniquePtr<VulkanSurface> createSurface(const HWND& hwnd) const;
#else
        /// @brief A callback that creates a surface from a Vulkan instance.
        typedef std::function<VkSurfaceKHR(const VkInstance&)> surface_callback;

        /// @brief Creates a surface using the @p predicate callback.
        ///
        /// @param predicate A callback that gets called with the backend instance handle and creates the surface instance
        /// @return The instance of the created surface.
        /// @see @ref surface_callback
        UniquePtr<VulkanSurface> createSurface(surface_callback predicate) const;
#endif // VK_USE_PLATFORM_WIN32_KHR

    public:
        /// @brief Returns `true`, if all elements of @p are contained by the a list of available extensions.
        ///
        /// @return `true`, if all elements of @p are contained by the a list of available extensions.
        /// @see @ref getAvailableInstanceExtensions
        static bool validateInstanceExtensions(Span<const String> extensions);

        /// @brief Returns a list of available extensions.
        ///
        /// @return A list of available extensions.
        /// @see @ref validateInstanceExtensions
        static Enumerable<String> getAvailableInstanceExtensions();

        /// @brief Returns `true`, if all elements of @p are contained by the a list of available validation layers.
        ///
        /// @return `true`, if all elements of @p are contained by the a list of available validation layers.
        /// @see @ref getInstanceValidationLayers
        static bool validateInstanceLayers(const Span<const String> validationLayers);

        /// @brief Returns a list of available validation layers.
        ///
        /// @return A list of available validation layers.
        /// @see @ref validateInstanceLayers
        static Enumerable<String> getInstanceValidationLayers();

        // IBackend interface.
    public:
        /// @copydoc IBackend::type
        BackendType type() const noexcept override;

        /// @copydoc IBackend::name
        StringView name() const noexcept override;

    protected:
        /// @copydoc IBackend::activate
        void activate() override;

        /// @copydoc IBackend::deactivate
        void deactivate() override;

        // RenderBackend interface.
    public:
        /// @copydoc RenderBackend::adapters
        const Array<SharedPtr<const VulkanGraphicsAdapter>>& adapters() const override;

        /// @copydoc RenderBackend::findAdapter(const Optional<UInt64>&) const
        const VulkanGraphicsAdapter* findAdapter(const Optional<UInt64>& adapterId = std::nullopt) const override;

        /// @copydoc RenderBackend::findAdapter(GpuPreference) const
        const VulkanGraphicsAdapter* findAdapter(GpuPreference preference) const override;

        /// @copydoc RenderBackend::registerDevice
        void registerDevice(const String& name, SharedPtr<VulkanDevice>&& device) override;

        /// @copydoc RenderBackend::releaseDevice
        void releaseDevice(const String& name) override;

        /// @copydoc RenderBackend::device(const String&)
        VulkanDevice* device(const String& name) override;

        /// @copydoc RenderBackend::device(const String&)
        const VulkanDevice* device(const String& name) const override;
    };

}

// NOLINTEND(bugprone-derived-method-shadowing-base-method)

#pragma warning(pop)