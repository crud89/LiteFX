#include <litefx/backends/vulkan.hpp>
#include <litefx/backends/vulkan_builders.hpp>

using namespace LiteFX::Rendering::Backends;

// ------------------------------------------------------------------------------------------------
// Implementation.
// ------------------------------------------------------------------------------------------------

class VulkanRenderPipeline::VulkanRenderPipelineImpl {
public:
	friend class VulkanRenderPipelineBuilder;
	friend class VulkanRenderPipeline;

private:
	struct InputAttachmentBindings {
		WeakPtr<const IFrameBufferView> view;
		Array<UniquePtr<VulkanDescriptorSet>> descriptorSets;
	};

	SharedPtr<VulkanPipelineLayout> m_layout;
	SharedPtr<VulkanShaderProgram> m_program;
	SharedPtr<VulkanInputAssembler> m_inputAssembler;
	SharedPtr<VulkanRasterizer> m_rasterizer;
	bool m_alphaToCoverage{ false };
	MultiSamplingLevel m_samples{ MultiSamplingLevel::x1 };
	SharedPtr<const VulkanRenderPass> m_renderPass;
	SharedPtr<IVulkanSampler> m_inputAttachmentSampler;
	Dictionary<const IFrameBuffer*, Dictionary<const IFrameBufferView*, InputAttachmentBindings>> m_inputAttachmentBindings;
	Dictionary<const IFrameBuffer*, size_t> m_frameBufferResizeTokens, m_frameBufferReleaseTokens;
	mutable std::mutex m_usageMutex;


public:
	VulkanRenderPipelineImpl(const VulkanRenderPass& renderPass, bool alphaToCoverage, const SharedPtr<VulkanPipelineLayout>& layout, const SharedPtr<VulkanShaderProgram>& shaderProgram, const SharedPtr<VulkanInputAssembler>& inputAssembler, const SharedPtr<VulkanRasterizer>& rasterizer) :
		m_layout(layout), m_program(shaderProgram), m_inputAssembler(inputAssembler), m_rasterizer(rasterizer), m_alphaToCoverage(alphaToCoverage), m_renderPass(renderPass.shared_from_this())
	{
		if (renderPass.inputAttachmentSamplerBinding().has_value())
			m_inputAttachmentSampler = renderPass.device().factory().createSampler();
	}

	VulkanRenderPipelineImpl(const VulkanRenderPass& renderPass) :
		m_renderPass(renderPass.shared_from_this())
	{
		if (renderPass.inputAttachmentSamplerBinding().has_value())
			m_inputAttachmentSampler = renderPass.device().factory().createSampler();
	}

	VulkanRenderPipelineImpl(VulkanRenderPipelineImpl&&) noexcept = delete;
	VulkanRenderPipelineImpl(const VulkanRenderPipelineImpl&) = delete;
	VulkanRenderPipelineImpl& operator=(VulkanRenderPipelineImpl&&) noexcept = delete;
	VulkanRenderPipelineImpl& operator=(const VulkanRenderPipelineImpl&) = delete;

	~VulkanRenderPipelineImpl()
	{
		// Stop listening to frame buffer events.
		for (auto [frameBuffer, token] : m_frameBufferResizeTokens)
			frameBuffer->resized -= token;

		for (auto [frameBuffer, token] : m_frameBufferReleaseTokens)
			frameBuffer->released -= token;
	}

public:
	VkPipeline initialize([[maybe_unused]] const VulkanRenderPipeline& parent, MultiSamplingLevel samples)
	{
		// Get the shader modules.
		auto& modules = m_program->modules();

		// Setup dynamic state.
		Array<VkDynamicState> dynamicStates { 
			VkDynamicState::VK_DYNAMIC_STATE_VIEWPORT_WITH_COUNT, 
			VkDynamicState::VK_DYNAMIC_STATE_SCISSOR_WITH_COUNT, 
			VkDynamicState::VK_DYNAMIC_STATE_LINE_WIDTH, 
			VkDynamicState::VK_DYNAMIC_STATE_BLEND_CONSTANTS,
			VkDynamicState::VK_DYNAMIC_STATE_STENCIL_REFERENCE
		};

		if (std::as_const(*m_rasterizer).depthStencilState().depthState().DepthBoundsTestEnable)
			dynamicStates.emplace_back(VK_DYNAMIC_STATE_DEPTH_BOUNDS);
		
		VkPipelineDynamicStateCreateInfo dynamicState = {};
		dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
		dynamicState.pDynamicStates = dynamicStates.data();
		dynamicState.dynamicStateCount = static_cast<UInt32>(dynamicStates.size());

		// Setup shader stages.
		LITEFX_TRACE(VULKAN_LOG, "Using shader program {0} with {1} modules...", static_cast<void*>(m_program.get()), modules.size());

		Array<VkPipelineShaderStageCreateInfo> shaderStages = modules 
			| std::views::transform([this](const auto& shaderModule) { return shaderModule->shaderStageDefinition(&m_layout->mappingInfo()); }) 
			| std::ranges::to<Array<VkPipelineShaderStageCreateInfo>>();

		// Setup the pipeline.
		m_samples = samples;
		auto pipeline = this->initializeGraphicsPipeline(parent, dynamicState, shaderStages);

#ifndef NDEBUG
		m_renderPass->device().setDebugName(pipeline, VK_OBJECT_TYPE_PIPELINE, parent.name());
#endif

		// Return the pipeline instance.
		return pipeline;

	}

	VkPipeline initializeGraphicsPipeline([[maybe_unused]] const VulkanRenderPipeline& parent, const VkPipelineDynamicStateCreateInfo& dynamicState, const LiteFX::Array<VkPipelineShaderStageCreateInfo>& shaderStages)
	{
		LITEFX_TRACE(VULKAN_LOG, "Creating render pipeline \"{1}\" for layout {0}...", static_cast<void*>(m_layout.get()), parent.name());

		// Setup rasterizer state.
		auto& rasterizer = std::as_const(*m_rasterizer.get());

		VkPipelineRasterizationConservativeStateCreateInfoEXT conservativeRasterizationInfo = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_CONSERVATIVE_STATE_CREATE_INFO_EXT,
			.conservativeRasterizationMode = VK_CONSERVATIVE_RASTERIZATION_MODE_OVERESTIMATE_EXT,
		};

		VkPipelineRasterizationDepthClipStateCreateInfoEXT depthClipState = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_DEPTH_CLIP_STATE_CREATE_INFO_EXT,
			.pNext = rasterizer.conservativeRasterization() ? &conservativeRasterizationInfo : nullptr,
			.depthClipEnable = rasterizer.depthClip()
		};

		VkPipelineRasterizationStateCreateInfo rasterizerState = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
			.pNext = &depthClipState,
			.depthClampEnable = VK_TRUE,			// Default behavior in DirectX 12.
			.rasterizerDiscardEnable = VK_FALSE,	// Not available in DirectX 12.
			.polygonMode = Vk::getPolygonMode(rasterizer.polygonMode()),
			.cullMode = Vk::getCullMode(rasterizer.cullMode()),
			.frontFace = rasterizer.cullOrder() == CullOrder::ClockWise ? VK_FRONT_FACE_CLOCKWISE : VK_FRONT_FACE_COUNTER_CLOCKWISE,
			.depthBiasEnable = rasterizer.depthStencilState().depthBias().Enable,
			.depthBiasConstantFactor = rasterizer.depthStencilState().depthBias().ConstantFactor,
			.depthBiasClamp = rasterizer.depthStencilState().depthBias().Clamp,
			.depthBiasSlopeFactor = rasterizer.depthStencilState().depthBias().SlopeFactor,
			.lineWidth = rasterizer.lineWidth()
		};

		LITEFX_TRACE(VULKAN_LOG, "Rasterizer state: {{ PolygonMode: {0}, CullMode: {1}, CullOrder: {2}, LineWidth: {3}, Depth Clip: {4}, Conservative Rasterization: {5} }}", 
			rasterizer.polygonMode(), rasterizer.cullMode(), rasterizer.cullOrder(), rasterizer.lineWidth(), rasterizer.depthClip(), rasterizer.conservativeRasterization());

		if (rasterizer.depthStencilState().depthBias().Enable)
			LITEFX_TRACE(VULKAN_LOG, "\tRasterizer depth bias: {{ Clamp: {0}, ConstantFactor: {1}, SlopeFactor: {2} }}", 
				rasterizer.depthStencilState().depthBias().Clamp, rasterizer.depthStencilState().depthBias().ConstantFactor, rasterizer.depthStencilState().depthBias().SlopeFactor);
		else
			LITEFX_TRACE(VULKAN_LOG, "\tRasterizer depth bias disabled.");

		// Setup input assembler state.
		VkPipelineVertexInputStateCreateInfo inputState = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
		VkPipelineInputAssemblyStateCreateInfo inputAssembly = { .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
		VkPipelineTessellationStateCreateInfo tessellationInfo = { .sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO };
		Array<VkVertexInputBindingDescription> vertexInputBindings;
		Array<VkVertexInputAttributeDescription> vertexInputAttributes;

		LITEFX_TRACE(VULKAN_LOG, "Input assembler state: {{ PrimitiveTopology: {0} }}", m_inputAssembler->topology());

		// Set primitive topology.
		inputAssembly.topology = Vk::getPrimitiveTopology(m_inputAssembler->topology());
		inputAssembly.primitiveRestartEnable = VK_FALSE;

		if (m_inputAssembler->topology() == PrimitiveTopology::PatchList)
			tessellationInfo.patchControlPoints = m_inputAssembler->controlPoints();

#ifndef NDEBUG
		auto vertexLayouts = std::ranges::distance(m_inputAssembler->vertexBufferLayouts());
#endif

// Parse vertex input descriptors.
		std::ranges::for_each(m_inputAssembler->vertexBufferLayouts(), [&, l = 0](const auto& layout) mutable {
			auto bufferAttributes = layout.attributes() | std::ranges::to<std::vector>();
			auto bindingPoint = layout.binding();

#ifdef NDEBUG
			(void)l; // Required as [[maybe_unused]] is not supported in captures.
#else
			LITEFX_TRACE(VULKAN_LOG, "Defining vertex buffer layout {0}/{1} {{ Attributes: {2}, Size: {3} bytes, Binding: {4} }}...", ++l, vertexLayouts, bufferAttributes.size(), layout.elementSize(), bindingPoint);
#endif

			VkVertexInputBindingDescription binding = {
				.binding = bindingPoint,
				.stride = static_cast<UInt32>(layout.elementSize()),
				.inputRate = layout.inputRate() == VertexBufferInputRate::Vertex ?
					VK_VERTEX_INPUT_RATE_VERTEX : VK_VERTEX_INPUT_RATE_INSTANCE
			};

			Array<VkVertexInputAttributeDescription> currentAttributes = bufferAttributes |
				std::views::transform([&bindingPoint, attributes = bufferAttributes.size(), i = 0] (auto& attribute) mutable {
#ifdef NDEBUG
					(void)attributes; // Required as [[maybe_unused]] is not supported in captures.
					(void)i;
#else
					LITEFX_TRACE(VULKAN_LOG, "\tAttribute {0}/{1}: {{ Location: {2}, Offset: {3}, Format: {4} }}", ++i, attributes, attribute.location(), attribute.offset(), attribute.format());
#endif

					VkVertexInputAttributeDescription descriptor{};
					descriptor.binding = bindingPoint;
					descriptor.location = attribute.location();
					descriptor.offset = attribute.offset();
					descriptor.format = Vk::getFormat(attribute.format());

					return descriptor;
				}) | std::ranges::to<Array<VkVertexInputAttributeDescription>>();

			vertexInputAttributes.insert(std::end(vertexInputAttributes), std::begin(currentAttributes), std::end(currentAttributes));
			vertexInputBindings.push_back(binding);
		});

		// Define vertex input state.
		inputState.vertexBindingDescriptionCount = static_cast<UInt32>(vertexInputBindings.size());
		inputState.pVertexBindingDescriptions = vertexInputBindings.data();
		inputState.vertexAttributeDescriptionCount = static_cast<UInt32>(vertexInputAttributes.size());
		inputState.pVertexAttributeDescriptions = vertexInputAttributes.data();

		// Setup viewport state (still required, even if all viewports and scissors are dynamic).
		VkPipelineViewportStateCreateInfo viewportState = { .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };

		// Setup multisampling state.
		VkPipelineMultisampleStateCreateInfo multisampling = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
			.rasterizationSamples = Vk::getSamples(m_samples),
			.sampleShadingEnable = VK_FALSE,
			.minSampleShading = 1.0f,
			.pSampleMask = nullptr,
			.alphaToCoverageEnable = m_alphaToCoverage,
			.alphaToOneEnable = VK_FALSE
		};

		// Setup color blend state.
		auto renderTargets = m_renderPass->renderTargets();
		Array<VkPipelineColorBlendAttachmentState> colorBlendAttachments;

		std::ranges::for_each(renderTargets, [&colorBlendAttachments](const RenderTarget& renderTarget) {
			if (renderTarget.type() == RenderTargetType::DepthStencil)
				return;

			colorBlendAttachments.push_back(VkPipelineColorBlendAttachmentState {
				.blendEnable = renderTarget.blendState().Enable,
				.srcColorBlendFactor = Vk::getBlendFactor(renderTarget.blendState().SourceColor),
				.dstColorBlendFactor = Vk::getBlendFactor(renderTarget.blendState().DestinationColor),
				.colorBlendOp = Vk::getBlendOperation(renderTarget.blendState().ColorOperation),
				.srcAlphaBlendFactor = Vk::getBlendFactor(renderTarget.blendState().SourceAlpha),
				.dstAlphaBlendFactor = Vk::getBlendFactor(renderTarget.blendState().DestinationAlpha),
				.alphaBlendOp = Vk::getBlendOperation(renderTarget.blendState().AlphaOperation),
				.colorWriteMask = static_cast<VkColorComponentFlags>(renderTarget.blendState().ChannelWriteMask)
			});
		});

		VkPipelineColorBlendStateCreateInfo colorBlending = {};
		colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
		colorBlending.logicOpEnable = VK_FALSE;
		colorBlending.logicOp = VK_LOGIC_OP_COPY;
		colorBlending.attachmentCount = static_cast<UInt32>(colorBlendAttachments.size());
		colorBlending.pAttachments = colorBlendAttachments.data();

		// Setup depth/stencil state.
		VkPipelineDepthStencilStateCreateInfo depthStencilState = {};
		depthStencilState.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
		depthStencilState.depthBoundsTestEnable = rasterizer.depthStencilState().depthState().DepthBoundsTestEnable;
		depthStencilState.depthTestEnable = rasterizer.depthStencilState().depthState().Enable;
		depthStencilState.depthWriteEnable = rasterizer.depthStencilState().depthState().Write;
		depthStencilState.depthCompareOp = Vk::getCompareOp(rasterizer.depthStencilState().depthState().Operation);
		depthStencilState.stencilTestEnable = rasterizer.depthStencilState().stencilState().Enable;
		depthStencilState.front.compareMask = rasterizer.depthStencilState().stencilState().ReadMask;
		depthStencilState.front.writeMask = rasterizer.depthStencilState().stencilState().WriteMask;
		depthStencilState.front.compareOp = Vk::getCompareOp(rasterizer.depthStencilState().stencilState().FrontFace.Operation);
		depthStencilState.front.failOp = Vk::getStencilOp(rasterizer.depthStencilState().stencilState().FrontFace.StencilFailOp);
		depthStencilState.front.passOp = Vk::getStencilOp(rasterizer.depthStencilState().stencilState().FrontFace.StencilPassOp);
		depthStencilState.front.depthFailOp = Vk::getStencilOp(rasterizer.depthStencilState().stencilState().FrontFace.DepthFailOp);
		depthStencilState.back.compareMask = rasterizer.depthStencilState().stencilState().ReadMask;
		depthStencilState.back.writeMask = rasterizer.depthStencilState().stencilState().WriteMask;
		depthStencilState.back.compareOp = Vk::getCompareOp(rasterizer.depthStencilState().stencilState().BackFace.Operation);
		depthStencilState.back.failOp = Vk::getStencilOp(rasterizer.depthStencilState().stencilState().BackFace.StencilFailOp);
		depthStencilState.back.passOp = Vk::getStencilOp(rasterizer.depthStencilState().stencilState().BackFace.StencilPassOp);
		depthStencilState.back.depthFailOp = Vk::getStencilOp(rasterizer.depthStencilState().stencilState().BackFace.DepthFailOp);

		// Setup rendering info for dynamic render pass.
		auto formats = renderTargets |
			std::views::filter([](auto& renderTarget) { return renderTarget.type() != RenderTargetType::DepthStencil; }) |
			std::views::transform([](auto& renderTarget) { return Vk::getFormat(renderTarget.format()); }) |
			std::ranges::to<Array<VkFormat>>();
		auto depthStencilFormats = renderTargets |
			std::views::filter([](auto& renderTarget) { return renderTarget.type() == RenderTargetType::DepthStencil; }) |
			std::views::transform([](auto& renderTarget) { return renderTarget.format(); }) |
			std::ranges::to<Array<Format>>();
		auto depthFormat = depthStencilFormats.size() > 0 && ::hasDepth(depthStencilFormats.front()) ? Vk::getFormat(depthStencilFormats.front()) : VK_FORMAT_UNDEFINED;
		auto stencilFormat = depthStencilFormats.size() > 0 && ::hasStencil(depthStencilFormats.front()) ? Vk::getFormat(depthStencilFormats.front()) : VK_FORMAT_UNDEFINED;

		VkPipelineRenderingCreateInfo renderingInfo = {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
			.viewMask = m_renderPass->viewMask(),
			.colorAttachmentCount = static_cast<UInt32>(formats.size()),
			.pColorAttachmentFormats = formats.data(),
			.depthAttachmentFormat = depthFormat,
			.stencilAttachmentFormat = stencilFormat
		};

		VkPipelineCreateFlags2CreateInfo pipelineFlags {
			.sType = VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO,
			.pNext = &renderingInfo,
			.flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT 
		};

		// Setup pipeline state.
		VkGraphicsPipelineCreateInfo pipelineInfo = {
			.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
			.pNext = &pipelineFlags,
			.stageCount = static_cast<UInt32>(shaderStages.size()),
			.pStages = shaderStages.data(),
			.pVertexInputState = &inputState,
			.pInputAssemblyState = &inputAssembly,
			.pTessellationState = &tessellationInfo,
			.pViewportState = &viewportState,
			.pRasterizationState = &rasterizerState,
			.pMultisampleState = &multisampling,
			.pDepthStencilState = &depthStencilState,
			.pColorBlendState = &colorBlending,
			.pDynamicState = &dynamicState,
			.layout = VK_NULL_HANDLE,
			.subpass = 0
		};

		VkPipeline pipeline{};
		raiseIfFailed(::vkCreateGraphicsPipelines(m_renderPass->device().handle(), VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline), "Unable to create render pipeline.");

		return pipeline;
	}

	void initializeInputAttachmentBindings(const VulkanFrameBuffer& frameBuffer, const SharedPtr<const IFrameBufferView>& view)
	{
		// Find out how many descriptor sets there are within the input attachments and which descriptors are bound.
		Dictionary<UInt32, Array<UInt32>> descriptorsPerSet;
		std::ranges::for_each(m_renderPass->inputAttachments(), [&descriptorsPerSet](auto& dependency) { descriptorsPerSet[dependency.binding().Space].push_back(dependency.binding().Register); });

		// Validate the descriptor sets, so that no descriptors are bound twice all descriptor sets are fully bound.
		for (auto& [set, descriptors] : descriptorsPerSet)
		{
			// Sort and check if there are duplicates.
			std::ranges::sort(descriptors);

			if (std::ranges::adjacent_find(descriptors) != descriptors.end()) [[unlikely]]
				throw RuntimeException("The descriptor set {0} has input attachment mappings that point to the same descriptor.", set);

			// Check if all descriptors in the set are mapped.
			auto& layout = m_layout->descriptorSet(set);

			for (auto& descriptor : layout.descriptors())
			{
				if (std::ranges::find(descriptors, descriptor.binding()) == descriptors.end()) [[unlikely]]
				{
					LITEFX_WARNING(VULKAN_LOG, "The descriptor set {0} is not fully mapped by the provided input attachments for the render pass.", set);
					break;
				}
			}
		}

		// Don't forget the sampler.
		auto& inputAttachmentSamplerBinding = m_renderPass->inputAttachmentSamplerBinding();

		if (inputAttachmentSamplerBinding.has_value())
		{
			auto space = inputAttachmentSamplerBinding.value().Space;
			auto layouts = m_layout->descriptorSets();

			if (auto samplerSet = std::ranges::find_if(layouts, [&](const SharedPtr<const VulkanDescriptorSetLayout>& set) { return set->space() == space; }); samplerSet != layouts.end())
			{
				if (descriptorsPerSet.contains(space)) [[unlikely]]
					throw RuntimeException("The input attachment sampler is defined in a descriptor set that contains input attachment descriptors. Samplers must be defined within their own space.");

				// Store the descriptor so it gets bound.
				descriptorsPerSet[space].push_back(inputAttachmentSamplerBinding.value().Register);
			}
		}

		// Allocate the input attachment bindings.
		this->allocateInputAttachmentBindings(descriptorsPerSet | std::views::keys, frameBuffer, view);
	}

	void allocateInputAttachmentBindings(const std::ranges::input_range auto& descriptorSets, const VulkanFrameBuffer& frameBuffer, const SharedPtr<const IFrameBufferView>& view) requires 
		std::is_convertible_v<std::ranges::range_value_t<decltype(descriptorSets)>, UInt32>
	{
		// Get the bindings for the frame buffer and drop the ones of views that have been released in the meantime.
		auto interfacePointer = static_cast<const IFrameBuffer*>(&frameBuffer);
		auto& frameBufferBindings = m_inputAttachmentBindings[interfacePointer];
		std::erase_if(frameBufferBindings, [](const auto& entry) { return entry.first != nullptr && entry.second.view.expired(); });

		// (Re-)initialize the bindings for the view.
		auto& bindings = frameBufferBindings[view.get()];
		bindings.view = view;
		bindings.descriptorSets.clear();

		// Initialize the descriptor set bindings.
		auto range = descriptorSets | std::views::transform([this](UInt32 set) { return std::move(m_layout->descriptorSet(set).allocate()); });

#ifdef __cpp_lib_containers_ranges
		bindings.descriptorSets.append_range(std::move(range));
#else
        bindings.descriptorSets.insert(std::end(bindings.descriptorSets), std::begin(range), std::end(range));
#endif

		// Listen to frame buffer events and update the bindings or remove the sets (on release). Only do this once per frame buffer, as there may be multiple views.
		if (!m_frameBufferResizeTokens.contains(interfacePointer))
		{
			m_frameBufferResizeTokens[interfacePointer] = frameBuffer.resized.add(std::bind(&VulkanRenderPipelineImpl::onFrameBufferResize, this, std::placeholders::_1, std::placeholders::_2));
			m_frameBufferReleaseTokens[interfacePointer] = frameBuffer.released.add(std::bind(&VulkanRenderPipelineImpl::onFrameBufferRelease, this, std::placeholders::_1, std::placeholders::_2));
		}
	}

	void updateInputAttachmentBindings(const VulkanFrameBuffer& frameBuffer, const IFrameBufferView* view, const Array<UniquePtr<VulkanDescriptorSet>>& bindings)
	{
		// Bind the layers covered by the view (or all layers, if the default view is used).
		UInt32 firstLayer = view == nullptr ? 0u : view->firstLayer();
		UInt32 layers = view == nullptr ? frameBuffer.layers() : view->layers();

		// Iterate the dependencies and update the binding for each one.
		std::ranges::for_each(m_renderPass->inputAttachments(), [&](auto& dependency) {
			for (auto& binding : bindings)
			{
				if (binding->layout().space() == dependency.binding().Space)
				{
					// Resolve the image and update the binding.
					auto& image = frameBuffer[dependency.renderTarget()]; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

					if (image.samples() != m_samples) [[unlikely]]
						LITEFX_WARNING(VULKAN_LOG, "The image multi sampling level {0} does not match the render pipeline multi sampling state {1}.", image.samples(), m_samples);

					// Attach the image from the right frame buffer to the descriptor set.
					binding->update(DescriptorBinding::inputAttachment(image, firstLayer, layers).at(dependency.binding().Register));
					break;
				}
			}
		});

		// If there's a sampler, bind it too.
		auto& inputAttachmentSamplerBinding = m_renderPass->inputAttachmentSamplerBinding();

		if (inputAttachmentSamplerBinding.has_value())
		{
			for (auto& binding : bindings)
			{
				if (binding->layout().space() == inputAttachmentSamplerBinding.value().Space)
				{
					binding->update(DescriptorBinding::sampler(*m_inputAttachmentSampler).at(inputAttachmentSamplerBinding.value().Register));
					break;
				}
			}
		}
	}

	void bindInputAttachments(const VulkanRenderPipeline& parent, const VulkanCommandBuffer& commandBuffer)
	{
		// If this is the first time, the current frame buffer is bound to the render pass, we need to allocate descriptors for it.
		auto frameBuffer = m_renderPass->activeFrameBuffer();

		if (frameBuffer == nullptr)
			throw RuntimeException("Cannot bind input attachments for inactive render pass.");

		auto view = m_renderPass->activeFrameBufferView();
		auto bindings = this->findInputAttachmentBindings(static_cast<const IFrameBuffer*>(frameBuffer.get()), view.get());

		if (bindings == nullptr)
		{
			// Allocate and update input attachment bindings.
			this->initializeInputAttachmentBindings(*frameBuffer, view);
			bindings = this->findInputAttachmentBindings(static_cast<const IFrameBuffer*>(frameBuffer.get()), view.get());
			this->updateInputAttachmentBindings(*frameBuffer, view.get(), *bindings);
		}

		// Bind the input attachment sets.
		auto descriptorSets = *bindings | std::views::transform([](auto& set) { return set.get(); }) | std::ranges::to<Array<const VulkanDescriptorSet*>>();
		commandBuffer.bind(descriptorSets, parent);
	}

	void onFrameBufferResize(const void* sender, const IFrameBuffer::ResizeEventArgs& /*args*/)
	{
		// Update the descriptors in the descriptor sets.
		// NOTE: No slicing here, as the event is always triggered by the frame buffer instance.
		auto frameBuffer = static_cast<const VulkanFrameBuffer*>(sender);
		auto match = m_inputAttachmentBindings.find(static_cast<const IFrameBuffer*>(sender));

		if (match == m_inputAttachmentBindings.end())
			return;

		// Drop the bindings of released views and update the remaining ones. The frame buffer re-creates the views of all layer ranges on resize.
		auto& frameBufferBindings = match->second;
		std::erase_if(frameBufferBindings, [](const auto& entry) { return entry.first != nullptr && entry.second.view.expired(); });

		for (auto& bindings : frameBufferBindings | std::views::values)
		{
			auto view = bindings.view.lock(); // Keep the view alive while updating. Is `nullptr` for the default view.
			this->updateInputAttachmentBindings(*frameBuffer, view.get(), bindings.descriptorSets);
		}
	}

	Array<UniquePtr<VulkanDescriptorSet>>* findInputAttachmentBindings(const IFrameBuffer* frameBuffer, const IFrameBufferView* view)
	{
		auto frameBufferBindings = m_inputAttachmentBindings.find(frameBuffer);

		if (frameBufferBindings == m_inputAttachmentBindings.end())
			return nullptr;

		auto bindings = frameBufferBindings->second.find(view);

		if (bindings == frameBufferBindings->second.end())
			return nullptr;

		// If a view has been released and a new view has been allocated at the same address, the bindings are stale and need to be re-created.
		if (view != nullptr && bindings->second.view.expired())
			return nullptr;

		return &bindings->second.descriptorSets;
	}

	void onFrameBufferRelease(const void* sender, const IFrameBuffer::ReleasedEventArgs& /*args*/)
	{
		// Get the frame buffer pointer.
		auto interfacePointer = static_cast<const IFrameBuffer*>(sender);

		// Release the descriptor sets.
		m_inputAttachmentBindings.erase(interfacePointer);

		// Release the tokens.
		m_frameBufferReleaseTokens.erase(interfacePointer);
		m_frameBufferResizeTokens.erase(interfacePointer);
	}
};

// ------------------------------------------------------------------------------------------------
// Interface.
// ------------------------------------------------------------------------------------------------

VulkanRenderPipeline::VulkanRenderPipeline(const VulkanRenderPass& renderPass, const SharedPtr<VulkanPipelineLayout>& layout, const SharedPtr<VulkanShaderProgram>& shaderProgram, const SharedPtr<VulkanInputAssembler>& inputAssembler, const SharedPtr<VulkanRasterizer>& rasterizer, MultiSamplingLevel samples, bool enableAlphaToCoverage, const String& name) :
	VulkanPipelineState(VK_NULL_HANDLE), m_impl(renderPass, enableAlphaToCoverage, layout, shaderProgram, inputAssembler, rasterizer)
{
	this->handle() = m_impl->initialize(*this, samples);

	if (!name.empty())
		this->name() = name;
}

VulkanRenderPipeline::VulkanRenderPipeline(const VulkanRenderPass& renderPass, const String& name) :
	VulkanPipelineState(VK_NULL_HANDLE), m_impl(renderPass)
{
	if (!name.empty())
		this->name() = name;
}

//VulkanRenderPipeline::VulkanRenderPipeline(VulkanRenderPipeline&&) noexcept = default;
//VulkanRenderPipeline& VulkanRenderPipeline::operator=(VulkanRenderPipeline&&) noexcept = default;

VulkanRenderPipeline::~VulkanRenderPipeline() noexcept
{
	::vkDestroyPipeline(m_impl->m_renderPass->device().handle(), this->handle(), nullptr);
}

SharedPtr<const VulkanShaderProgram> VulkanRenderPipeline::program() const noexcept
{
	return m_impl->m_program;
}

SharedPtr<const VulkanPipelineLayout> VulkanRenderPipeline::layout() const noexcept 
{
	return m_impl->m_layout;
}

SharedPtr<VulkanInputAssembler> VulkanRenderPipeline::inputAssembler() const noexcept 
{
	return m_impl->m_inputAssembler;
}

SharedPtr<VulkanRasterizer> VulkanRenderPipeline::rasterizer() const noexcept
{
	return m_impl->m_rasterizer;
}

bool VulkanRenderPipeline::alphaToCoverage() const noexcept
{
	return m_impl->m_alphaToCoverage;
}

MultiSamplingLevel VulkanRenderPipeline::samples() const noexcept
{
	return m_impl->m_samples;
}

void VulkanRenderPipeline::updateSamples(MultiSamplingLevel samples)
{
	// Release all frame buffer bindings.
	m_impl->m_inputAttachmentBindings.clear();

	// Release current pipeline state.
	::vkDestroyPipeline(m_impl->m_renderPass->device().handle(), this->handle(), nullptr);

	// Rebuild the pipeline.
	this->handle() = m_impl->initialize(*this, samples);
}

VkPipelineBindPoint VulkanRenderPipeline::pipelineType() const noexcept
{
	return VK_PIPELINE_BIND_POINT_GRAPHICS;
}

void VulkanRenderPipeline::use(const VulkanCommandBuffer& commandBuffer) const
{
	::vkCmdBindPipeline(commandBuffer.handle(), VK_PIPELINE_BIND_POINT_GRAPHICS, this->handle());

	// Set the line width (in case it has been changed). Currently we do not expose an command buffer interface for this, since this is mostly unsupported anyway and has no D3D12 counter-part.
	::vkCmdSetLineWidth(commandBuffer.handle(), std::as_const(*m_impl->m_rasterizer).lineWidth());

	// NOTE: The same pipeline can be used from multiple multi-threaded command buffers, in which case we need to prevent multiple threads 
	//       from attempting to initialize the bindings on first use.
	std::lock_guard<std::mutex> lock(m_impl->m_usageMutex);

	// Bind the input attachments and the input attachment sampler.
	m_impl->bindInputAttachments(*this, commandBuffer);
}

#if defined(LITEFX_BUILD_DEFINE_BUILDERS)
// ------------------------------------------------------------------------------------------------
// Builder interface.
// ------------------------------------------------------------------------------------------------

VulkanRenderPipelineBuilder::VulkanRenderPipelineBuilder(const VulkanRenderPass& renderPass, const String& name) :
	RenderPipelineBuilder(UniquePtr<VulkanRenderPipeline>(new VulkanRenderPipeline(renderPass)))
{
	this->instance()->name() = name;
}

VulkanRenderPipelineBuilder::~VulkanRenderPipelineBuilder() noexcept = default;

void VulkanRenderPipelineBuilder::build()
{
	auto instance = this->instance();
	instance->m_impl->m_layout = this->state().pipelineLayout;
	instance->m_impl->m_program = this->state().shaderProgram;
	instance->m_impl->m_inputAssembler = this->state().inputAssembler;
	instance->m_impl->m_rasterizer = this->state().rasterizer;
	instance->m_impl->m_alphaToCoverage = this->state().enableAlphaToCoverage;
	instance->handle() = instance->m_impl->initialize(*instance, this->state().samples);
}
#endif // defined(LITEFX_BUILD_DEFINE_BUILDERS)