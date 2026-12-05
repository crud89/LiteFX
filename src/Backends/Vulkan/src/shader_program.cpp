#include <litefx/backends/vulkan.hpp>
#include <litefx/backends/vulkan_builders.hpp>
#include <spirv-reflect/spirv_reflect.h>
#include <fstream>
#include <numeric>

using namespace LiteFX::Rendering::Backends;

// ------------------------------------------------------------------------------------------------
// Formatter for SpvReflectResult.
// ------------------------------------------------------------------------------------------------

template <>
struct LITEFX_VULKAN_API std::formatter<SpvReflectResult> : std::formatter<std::string_view> {
    auto format(SpvReflectResult t, std::format_context& ctx) {
        string_view name;

        switch (t)
        {
        case SPV_REFLECT_RESULT_SUCCESS: name = "SPV_REFLECT_RESULT_SUCCESS"; break;
        case SPV_REFLECT_RESULT_NOT_READY: name = "SPV_REFLECT_RESULT_NOT_READY"; break;
        case SPV_REFLECT_RESULT_ERROR_PARSE_FAILED: name = "SPV_REFLECT_RESULT_ERROR_PARSE_FAILED"; break;
        case SPV_REFLECT_RESULT_ERROR_ALLOC_FAILED: name = "SPV_REFLECT_RESULT_ERROR_ALLOC_FAILED"; break;
        case SPV_REFLECT_RESULT_ERROR_RANGE_EXCEEDED: name = "SPV_REFLECT_RESULT_ERROR_RANGE_EXCEEDED"; break;
        case SPV_REFLECT_RESULT_ERROR_NULL_POINTER: name = "SPV_REFLECT_RESULT_ERROR_NULL_POINTER"; break;
        case SPV_REFLECT_RESULT_ERROR_INTERNAL_ERROR: name = "SPV_REFLECT_RESULT_ERROR_INTERNAL_ERROR"; break;
        case SPV_REFLECT_RESULT_ERROR_COUNT_MISMATCH: name = "SPV_REFLECT_RESULT_ERROR_COUNT_MISMATCH"; break;
        case SPV_REFLECT_RESULT_ERROR_ELEMENT_NOT_FOUND: name = "SPV_REFLECT_RESULT_ERROR_ELEMENT_NOT_FOUND"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_CODE_SIZE: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_CODE_SIZE"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_MAGIC_NUMBER: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_MAGIC_NUMBER"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_EOF: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_EOF"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ID_REFERENCE: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ID_REFERENCE"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_SET_NUMBER_OVERFLOW: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_SET_NUMBER_OVERFLOW"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_STORAGE_CLASS: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_STORAGE_CLASS"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_RECURSION: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_RECURSION"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_INSTRUCTION: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_INSTRUCTION"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_BLOCK_DATA: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_UNEXPECTED_BLOCK_DATA"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_BLOCK_MEMBER_REFERENCE: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_BLOCK_MEMBER_REFERENCE"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ENTRY_POINT: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_ENTRY_POINT"; break;
        case SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_EXECUTION_MODE: name = "SPV_REFLECT_RESULT_ERROR_SPIRV_INVALID_EXECUTION_MODE"; break;
        default: name = "Status: unknown"; break;
        }

        return formatter<string_view>::format(name, ctx);
    }
};

// ------------------------------------------------------------------------------------------------
// Implementation.
// ------------------------------------------------------------------------------------------------

class VulkanShaderProgram::VulkanShaderProgramImpl {
public:
    friend class VulkanShaderProgramBuilder;
    friend class VulkanShaderProgram;

private:
    Array<UniquePtr<const VulkanShaderModule>> m_modules;
    SharedPtr<const VulkanDevice> m_device;

private:
    struct DescriptorInfo {
    public:
        UInt32 location{};
        UInt32 elementSize{};
        UInt32 elements{};
        UInt32 inputAttachmentIndex{};
        DescriptorType type{ DescriptorType::ConstantBuffer };
        DescriptorImageLayout imageLayout{ DescriptorImageLayout::None };
        SharedPtr<IVulkanSampler> staticSampler{};
        bool unbounded{ false }, local{ false };

        bool equals(const DescriptorInfo& rhs)
        {
            return
                this->location == rhs.location &&
                this->elements == rhs.elements &&
                this->elementSize == rhs.elementSize &&
                this->type == rhs.type &&
                this->imageLayout == rhs.imageLayout &&
                this->unbounded == rhs.unbounded &&
                this->local == rhs.local;
        }
    };

    struct DescriptorSetInfo {
    public:
        UInt32 space{};
        ShaderStage stage{ ShaderStage::Other };
        Array<DescriptorInfo> descriptors;
    };

    struct PushConstantRangeInfo {
    public:
        ShaderStage stage;
        UInt32 offset;
        UInt32 size;
    };

public:
    VulkanShaderProgramImpl(const VulkanDevice& device, Enumerable<UniquePtr<const VulkanShaderModule>>&& modules) :
        m_device(device.shared_from_this())
    {
        m_modules = std::move(modules) | std::views::as_rvalue | std::ranges::to<std::vector>();
    }

    VulkanShaderProgramImpl(const VulkanDevice& device) :
        m_device(device.shared_from_this())
    {
    }

public:
    void validate()
    {
        // First check if there are any modules at all, or any that are uninitialized.
        if (m_modules.empty()) [[unlikely]]
            return; // Not exactly a reason to throw, but rather an empty group cannot be meaningful used anyway.

        if (std::ranges::contains(m_modules, std::unique_ptr<VulkanShaderModule>(nullptr))) [[unlikely]]
            throw InvalidArgumentException("modules", "At least one of the shader modules is not initialized.");

        // Check if there are combinations, that are not supported.
        Dictionary<ShaderStage, UInt32> shaders = {
            { ShaderStage::Compute, 0 },
            { ShaderStage::Vertex, 0 },
            { ShaderStage::Geometry, 0 },
            { ShaderStage::TessellationControl, 0 },
            { ShaderStage::TessellationEvaluation, 0 },
            { ShaderStage::Fragment, 0 },
            { ShaderStage::Task, 0 },
            { ShaderStage::Mesh, 0 },
            { ShaderStage::RayGeneration, 0 },
            { ShaderStage::Miss, 0 },
            { ShaderStage::Callable, 0 },
            { ShaderStage::AnyHit, 0 },
            { ShaderStage::ClosestHit, 0 },
            { ShaderStage::Intersection, 0 }
        };

        std::ranges::for_each(m_modules, [&shaders](auto& module) { shaders[module->type()]++; });

        bool containsComputeGroup    = shaders[ShaderStage::Compute] > 0;
        bool containsGraphicsGroup   = shaders[ShaderStage::Vertex] > 0 || shaders[ShaderStage::Geometry] > 0 || shaders[ShaderStage::TessellationControl] > 0 || shaders[ShaderStage::TessellationEvaluation] > 0;
        bool containsFragmentGroup   = shaders[ShaderStage::Fragment] > 0;
        bool containsMeshGroup       = shaders[ShaderStage::Task] > 0 || shaders[ShaderStage::Mesh] > 0;
        bool containsRaytracingGroup = shaders[ShaderStage::RayGeneration] > 0 || shaders[ShaderStage::Miss] > 0 || shaders[ShaderStage::Callable] > 0 || shaders[ShaderStage::AnyHit] > 0 || shaders[ShaderStage::ClosestHit] > 0 || shaders[ShaderStage::Intersection] > 0;

        // Compute groups must be compute only.
        if (containsComputeGroup)
        {
            if (containsGraphicsGroup || containsMeshGroup || containsFragmentGroup || containsRaytracingGroup) [[unlikely]]
                throw InvalidArgumentException("modules", "The provided shader modules mix compute shaders with non-compute shaders.");
            if (shaders[ShaderStage::Compute] > 1) [[unlikely]]
                throw InvalidArgumentException("modules", "If a shader program contains a compute shader, it must contain only one shader module.");

            return;
        }

        // No compute shaders from this point - are we on a ray-tracing group?
        if (containsRaytracingGroup)
        {
            if (containsGraphicsGroup || containsMeshGroup || containsFragmentGroup) [[unlikely]]
                throw InvalidArgumentException("modules", "If a shader program contains ray-tracing shaders, it must only contain ray-tracing shaders.");
            if (shaders[ShaderStage::RayGeneration] != 1) [[unlikely]]
                throw InvalidArgumentException("modules", "If ray-tracing shaders are present, there must also be exactly one ray generation shader.");
                
            return;
        }

        // No ray-tracing from this point... next are mesh shaders.
        if (containsMeshGroup)
        {
            if (containsGraphicsGroup) [[unlikely]]
                throw InvalidArgumentException("modules", "Mesh shaders must not be combined with graphics shaders.");
            if (shaders[ShaderStage::Fragment] != 1) [[unlikely]]
                throw InvalidArgumentException("modules", "In a mesh shader program, there must be exactly one fragment/pixel shader.");
            if (shaders[ShaderStage::Mesh] != 1) [[unlikely]]
                throw InvalidArgumentException("modules", "In a mesh shader program, there must be exactly one mesh shader.");
            if (shaders[ShaderStage::Task] > 1) [[unlikely]]
                throw InvalidArgumentException("modules", "In a mesh shader program, there must be at most one mesh shader.");

            return;
        }

        // Now on to the standard graphics shaders.
        if (containsGraphicsGroup)
        {
            if (shaders[ShaderStage::Fragment] != 1) [[unlikely]]
                throw InvalidArgumentException("modules", "In a graphics shader program, there must be exactly one fragment/pixel shader.");
            if (shaders[ShaderStage::Vertex] != 1) [[unlikely]]
                throw InvalidArgumentException("modules", "In a graphics shader program, there must be exactly one vertex shader.");
            if (shaders[ShaderStage::TessellationControl] > 1 || shaders[ShaderStage::TessellationEvaluation] > 1 || shaders[ShaderStage::Geometry] > 1) [[unlikely]]
                throw InvalidArgumentException("modules", "In a graphics shader program, there must be at most one geometry, tessellation control/domain or tessellation evaluation/hull shader.");

            return;
        }

        // Finally, let's check if there's a lonely fragment shader.
        if (containsFragmentGroup) [[unlikely]]
            throw InvalidArgumentException("modules", "A shader program that contains only a fragment/pixel shader is not valid.");
    }

    SharedPtr<VulkanPipelineLayout> reflectPipelineLayout(Enumerable<PipelineBindingHint> hints)
    {
        // Put the hints into a map so we can easier look them up.
        auto hintsMap = hints
            | std::views::transform([](const auto& hint) -> std::pair<DescriptorBindingPoint, PipelineBindingHint> { return { hint.Binding, hint }; })
            | std::ranges::to<std::map>();

        // First, filter the descriptor sets and push constant ranges.
        Dictionary<UInt32, DescriptorSetInfo> descriptorSetLayouts;
        Array<PushConstantRangeInfo> pushConstantRanges;

        // Track if any shader indexes the global descriptor heaps directly. DXC emulates the heaps as bindings in a reserved descriptor set.
        bool directlyAccessResourceHeap{ false }, directlyAccessSamplerHeap{ false };

        // Extract reflection data from all shader modules.
        std::ranges::for_each(m_modules, [&](auto& shaderModule) {
            // Read the file and initialize a reflection module.
            auto bytecode = shaderModule->bytecode();
            spv_reflect::ShaderModule reflection(bytecode.size() * sizeof(UInt32), bytecode.data());
            auto result = reflection.GetResult();

            if (result != SPV_REFLECT_RESULT_SUCCESS) [[unlikely]]
                throw RuntimeException("Unable to reflect shader module (Error {0:x}).", static_cast<UInt32>(reflection.GetResult()));

            // Get the number of descriptor sets and push constants.
            UInt32 descriptorSetCount{}, pushConstantCount{};

            // NOLINTBEGIN(bugprone-assignment-in-if-condition)
            if ((result = reflection.EnumerateDescriptorSets(&descriptorSetCount, nullptr)) != SPV_REFLECT_RESULT_SUCCESS) [[unlikely]]
                throw RuntimeException("Unable to get descriptor set count (Error {0:x}).", static_cast<UInt32>(result));

            if ((result = reflection.EnumeratePushConstantBlocks(&pushConstantCount, nullptr)) != SPV_REFLECT_RESULT_SUCCESS) [[unlikely]]
                throw RuntimeException("Unable to get push constants count (Error {0:x}).", static_cast<UInt32>(result));

            // Acquire the descriptor sets and push constants.
            Array<SpvReflectDescriptorSet*> descriptorSets(descriptorSetCount);
            Array<SpvReflectBlockVariable*> pushConstants(pushConstantCount);

            if ((result = reflection.EnumerateDescriptorSets(&descriptorSetCount, descriptorSets.data())) != SPV_REFLECT_RESULT_SUCCESS) [[unlikely]]
                throw RuntimeException("Unable to enumerate descriptor sets (Error {0:x}).", static_cast<UInt32>(result));

            if ((result = reflection.EnumeratePushConstantBlocks(&pushConstantCount, pushConstants.data())) != SPV_REFLECT_RESULT_SUCCESS) [[unlikely]]
                throw RuntimeException("Unable to enumerate push constants (Error {0:x}).", static_cast<UInt32>(result));
            // NOLINTEND(bugprone-assignment-in-if-condition)
            
            // Parse the descriptor sets.
            std::ranges::for_each(descriptorSets, [&shaderModule, &descriptorSetLayouts, &directlyAccessResourceHeap, &directlyAccessSamplerHeap](const SpvReflectDescriptorSet* descriptorSet) {
                // The reserved heap set is mapped onto the global descriptor heaps and never becomes a descriptor set layout. DXC aliases all heap types on the same binding, so checking 
                // the binding number is sufficient.
                // TODO: Remove once DXC's native descriptor heap lowering is used, as heap accesses don't produce bindings anymore then.
                if (descriptorSet->set == VulkanPipelineLayout::DESCRIPTOR_HEAP_SPACE)
                {
                    for (UInt32 b{ 0 }; b < descriptorSet->binding_count; ++b)
                    {
                        auto binding = descriptorSet->bindings[b]->binding; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)

                        if (binding == VulkanPipelineLayout::RESOURCE_HEAP_BINDING)
                            directlyAccessResourceHeap = true;
                        else if (binding == VulkanPipelineLayout::SAMPLER_HEAP_BINDING)
                            directlyAccessSamplerHeap = true;
                        else [[unlikely]]
                            throw RuntimeException("The shader declares a descriptor at binding {0} of the reserved descriptor heap set {1}. Note that UAV counters on heap resources are not supported.", binding, descriptorSet->set);
                    }

                    return;
                }

                // Get all descriptor layouts.
                Array<DescriptorInfo> descriptors(descriptorSet->binding_count);

                std::ranges::generate(descriptors, [&descriptorSet, &shaderModule, i = 0]() mutable {
                    // We reject UAV counters as unsupported. Instead use a RWByteAddressBuffer for the counter and increment it using InterlockedAdd. This is effectively the way
                    // those counters work under the hood anyway. Refer to the indirect rendering sample for an example on how to implement this.
                    // NOTE: This check only works for DXC with debug names, so it may get skipped for other compilers or if debug names are stripped, in which case you will encounter 
                    //       an error further down the line.
                    auto isUavCounter = [](const SpvReflectDescriptorBinding* binding) static noexcept -> bool {
                        auto typeName = binding->type_description != nullptr && binding->type_description->type_name != nullptr ? 
                            std::string_view { binding->type_description->type_name } : std::string_view {};
                        auto name = binding->name != nullptr ? 
                            std::string_view { binding->name } : std::string_view {};

                        return typeName == "type.ACSBuffer.counter" || name.starts_with("counter.var.");
                    };

                    // Get the descriptor.
                    auto descriptor = descriptorSet->bindings[i++]; // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
                    
                    // Reject UAV counters (see above).
                    if (isUavCounter(descriptor))
                        throw RuntimeException("The shader uses a UAV counter at binding {0} (space {1}), which is not supported. Use a separate RWByteAddressBuffer and InterlockedAdd instead.", descriptor->binding, descriptor->set);

                    // Filter the descriptor type.
                    DescriptorType type{ DescriptorType::ConstantBuffer };
                    UInt32 inputAttachmentIndex = 0;

                    switch (descriptor->descriptor_type)
                    {
                    default: throw RuntimeException("Unsupported descriptor type detected.");
                    case SPV_REFLECT_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER:     throw RuntimeException("The shader exposes a combined image samplers, which is currently not supported.");
                    case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC:
                    case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC:     throw RuntimeException("The shader exposes a dynamic buffer, which is currently not supported.");
                    case SPV_REFLECT_DESCRIPTOR_TYPE_INPUT_ATTACHMENT:           type = DescriptorType::InputAttachment; inputAttachmentIndex = descriptor->input_attachment_index; break;
                    case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLER:                    type = DescriptorType::Sampler; break;
                    case SPV_REFLECT_DESCRIPTOR_TYPE_SAMPLED_IMAGE:              type = DescriptorType::Texture; break;
                    case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_IMAGE:              type = DescriptorType::RWTexture; break;
                    case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_BUFFER:             type = DescriptorType::ConstantBuffer; break;
                    case SPV_REFLECT_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER:       type = DescriptorType::Buffer; break;
                    case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER:       type = DescriptorType::RWBuffer; break;
                    case SPV_REFLECT_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR: type = DescriptorType::AccelerationStructure; break;
                    case SPV_REFLECT_DESCRIPTOR_TYPE_STORAGE_BUFFER:
                    {
                        // NOTE: Storage buffers need special care here. For more information see: 
                        //       https://github.com/microsoft/DirectXShaderCompiler/blob/main/docs/SPIR-V.rst#constant-texture-structured-byte-buffers.
                        //       Structured buffers and byte address buffers all translate into storage buffers, which in Vulkan terms only differ in how they are bound. We still try to approximate 
                        //       which buffer type was used for compilation, but at least for how Vulkan is concerned it does not matter anyway.
                        // TODO: There's also  `TextureBuffer`/`tbuffer`, that lands here. But how does it relate to texel buffers?
                        
                        // All buffers should have at least one member that stores the type info about the contained type. Descriptor arrays are of type `SpvOpTypeRuntimeArray`. To differentiate
                        // between `ByteAddressBuffer` and `StructuredBuffer`, we check the type flags of the first member. If it identifies an array of DWORDs, we treat the descriptor as 
                        // `ByteAddressBuffer`, though it could be a flavor of `StructuredBuffer<int>`. This is conceptually identical, so it ultimately makes no difference.
                        if ((descriptor->type_description->members[0].type_flags & SPV_REFLECT_TYPE_FLAG_STRUCT) == SPV_REFLECT_TYPE_FLAG_STRUCT) // NOLINT(cppcoreguidelines-pro-bounds-pointer-arithmetic)
                            type = (descriptor->resource_type & SPV_REFLECT_RESOURCE_FLAG_SRV) == SPV_REFLECT_RESOURCE_FLAG_SRV ? DescriptorType::StructuredBuffer : DescriptorType::RWStructuredBuffer;
                        else
                            type = (descriptor->resource_type & SPV_REFLECT_RESOURCE_FLAG_SRV) == SPV_REFLECT_RESOURCE_FLAG_SRV ? DescriptorType::ByteAddressBuffer : DescriptorType::RWByteAddressBuffer;

                        break;
                    }
                    }

                    // Reflect how image descriptors are accessed by the shader.
                    auto imageLayout = DescriptorImageLayout::None;

                    if (type == DescriptorType::Texture || type == DescriptorType::RWTexture || type == DescriptorType::InputAttachment)
                    {
                        switch (descriptor->image.dim)
                        {
                        case SpvDim1D:          imageLayout = descriptor->image.arrayed ? DescriptorImageLayout::Texture1DArray : DescriptorImageLayout::Texture1D; break;
                        case SpvDim2D:          imageLayout = descriptor->image.arrayed ? DescriptorImageLayout::Texture2DArray : DescriptorImageLayout::Texture2D; break;
                        case SpvDim3D:          imageLayout = DescriptorImageLayout::Texture3D; break;
                        case SpvDimCube:        imageLayout = descriptor->image.arrayed ? DescriptorImageLayout::TextureCubeArray : DescriptorImageLayout::TextureCube; break;
                        case SpvDimSubpassData: imageLayout = descriptor->image.arrayed ? DescriptorImageLayout::Texture2DArray : DescriptorImageLayout::Texture2D; break;
                        default: throw RuntimeException("The shader exposes an image at binding {0} (space {1}) with an unsupported dimension.", descriptor->binding, descriptor->set);
                        }
                    }

                    // Count the array elements.
                    // NOTE: Actually there is a difference between declaring a descriptor an array (e.g. `StructuredBuffer<T> buffers[10]`) and declaring an array of descriptors 
                    //       (e.g. `StructuredBuffer<T> buffers[]`). The first variant only takes up a single descriptor, to which a buffer array can be bound. The second variant describes an 
                    //       variable-sized array of descriptors (aka runtime array). In the engine we treat both identically. A runtime array is defined as a descriptor with 0xFFFFFFFF elements.
                    //       Theoretically, we could bind a buffer array to an descriptor within a descriptor array, which is currently an unsupported use case. In the future, we might want to have
                    //       a separate descriptor flag for descriptor arrays and array descriptors and also provide methods to bind them both.
                    UInt32 descriptors = 1;

                    if (descriptor->type_description->op == SpvOp::SpvOpTypeRuntimeArray)
                        descriptors = std::numeric_limits<UInt32>::max();
                    else
                        for (UInt32 d(0); d < descriptor->array.dims_count; ++d)
                            descriptors *= descriptor->array.dims[d];

                    // Mark the descriptor as local if the module declares its binding point as local.
                    auto& localBinding = shaderModule->shaderLocalDescriptor();

                    // Create the descriptor layout.
                    return DescriptorInfo { 
                        .location = descriptor->binding, 
                        .elementSize = descriptor->block.padded_size, 
                        .elements = descriptors, 
                        .inputAttachmentIndex = inputAttachmentIndex, 
                        .type = type, 
                        .imageLayout = imageLayout,
                        .unbounded = descriptor->type_description->op == SpvOp::SpvOpTypeRuntimeArray, 
                        .local = localBinding.has_value() && localBinding->Register == descriptor->binding && localBinding->Space == descriptor->set };
                });

                if (!descriptorSetLayouts.contains(descriptorSet->set))
                    descriptorSetLayouts.insert(std::make_pair(descriptorSet->set, DescriptorSetInfo{ .space = descriptorSet->set, .stage = shaderModule->type(), .descriptors = descriptors }));
                else
                {
                    // If the set already exists in another stage, merge it.
                    auto& layout = descriptorSetLayouts[descriptorSet->set];

                    for (auto& descriptor : descriptors)
                    {
                        // Add the descriptor, if no other descriptor has been bound to the location. Otherwise, check if the descriptors are equal and drop it, if they aren't.
                        if (auto match = std::ranges::find_if(layout.descriptors, [&descriptor](const DescriptorInfo& element) { return element.location == descriptor.location; }); match == layout.descriptors.end())
                            layout.descriptors.push_back(descriptor);
                        else if (!descriptor.equals(*match))
                            LITEFX_WARNING(VULKAN_LOG, "Mismatching descriptors detected: the descriptor at location {0} ({3} elements with size of {4} bytes, image layout {9}) of the descriptor set {1} in shader stage {2} conflicts with a descriptor from at least one other shader stage and will be dropped (conflicts with descriptor of type {8} in stage/s {5} with {6} elements of {7} bytes, image layout {10}).",
                                descriptor.location, descriptorSet->set, shaderModule->type(), descriptor.elements, descriptor.elementSize, layout.stage, match->elements, match->elementSize, match->type, descriptor.imageLayout, match->imageLayout);
                    }

                    // Store the stage.
                    layout.stage = shaderModule->type() | layout.stage;
                }
            });

            // Parse push constants.
            std::ranges::for_each(pushConstants, [&shaderModule, &pushConstantRanges](const SpvReflectBlockVariable* pushConstant) {
                pushConstantRanges.emplace_back(shaderModule->type(), pushConstant->absolute_offset, pushConstant->padded_size);
            });
        });

        // Patch the descriptor set layouts and push constant ranges based on the pipeline binding hints.
        std::ranges::for_each(descriptorSetLayouts | std::views::values, [&](auto& descriptorSet) {
            for (size_t i{ 0 }; i < descriptorSet.descriptors.size(); ++i)
            {
                // Get the current descriptor.
                auto& descriptor = descriptorSet.descriptors[i]; // NOLINT(cppcoreguidelines-pro-bounds-avoid-unchecked-container-access)

                // See if there's a hint about the binding.
                auto hint = PipelineBindingHint::hint_type{ };
                auto binding = DescriptorBindingPoint{ .Register = descriptor.location, .Space = descriptorSet.space };

                if (hintsMap.contains(binding))
                    hint = hintsMap[binding].Hint;

                // Create patch lambdas.
                auto samplerHintCallback = [&](const PipelineBindingHint::StaticSamplerHint& hint) {
                    // Vulkan does not deduce immutable samplers from reflection, so we can define it using this hint. However, we need to make sure it addresses a sampler 
                    // binding first.
                    auto sampler = std::dynamic_pointer_cast<IVulkanSampler>(hint.StaticSampler);

                    if (descriptor.type != DescriptorType::Sampler)
                        LITEFX_WARNING(VULKAN_LOG, "A hint for binding {0} at space {1} indicates a static sampler, but the descriptor does not bind a sampler. The hint will be ignored.", descriptor.location, descriptorSet.space);
                    else if (sampler != nullptr)
                        descriptor.staticSampler = sampler;
                };

                auto pushConstantsHintCallback = [&](const PipelineBindingHint::PushConstantsHint& hint) {
                    // Push constant ranges are always parsed from shader reflection, so we merely validate them using the hint. In Vulkan, push constants are not mapped to 
                    // a descriptor set. Hitting this point means that a descriptor at this binding has been defined, so if we end up here, we issue a warning, as the hint
                    // contradicts the layout.
                    if (hint.AsPushConstants)
                        LITEFX_WARNING(VULKAN_LOG, "A hint for binding {0} at space {1} indicates a push constants range, but a standard descriptor was bound here. In Vulkan push constants do not bind to a descriptor set, but a hint for the descriptor set indicates that the binding should be reserved for one anyway, perhaps to preserve compatibility with other backends. The hint will be ignored.", descriptor.location, descriptorSet.space);
                };

                auto shaderStageHintCallback = [&](const PipelineBindingHint::ShaderStageHint& hint) {
                    // Simply mask in the stage into the parent descriptor set mask.
                    descriptorSet.stage |= hint.Stages;
                };

                // If the descriptor binds a sampler and the hint is a static sampler, patch it.
                std::visit(type_switch{
                    [](const std::monostate&) {}, // Default: don't patch anything
                    samplerHintCallback, pushConstantsHintCallback, shaderStageHintCallback
                }, hint);
            }
        });

        // Create the descriptor set layouts.
        auto descriptorSets = [](SharedPtr<const VulkanDevice> device, Dictionary<UInt32, DescriptorSetInfo> descriptorSetLayouts) -> std::generator<SharedPtr<VulkanDescriptorSetLayout>> {
            for (auto it = descriptorSetLayouts.begin(); it != descriptorSetLayouts.end(); ++it) {
                auto space = it->second.space;
                auto stage = it->second.stage;

                auto descriptorLayouts = it->second.descriptors | std::views::transform([](const auto& descriptor) -> VulkanDescriptorLayout {
                        if (descriptor.type == DescriptorType::Sampler && descriptor.staticSampler != nullptr)
                            return { *descriptor.staticSampler, descriptor.location };
                        else if (descriptor.type == DescriptorType::InputAttachment)
                            return { descriptor.location, descriptor.inputAttachmentIndex, descriptor.imageLayout };
                        else [[likely]]
                            return { descriptor.type, descriptor.location, descriptor.elementSize, descriptor.imageLayout, descriptor.elements, descriptor.unbounded, descriptor.local };
                    }) | std::ranges::to<std::vector>();

                co_yield VulkanDescriptorSetLayout::create(*device, descriptorLayouts, space, stage);
            }
        }(m_device, std::move(descriptorSetLayouts)) | std::ranges::to<Array<SharedPtr<VulkanDescriptorSetLayout>>>();

        // Create the push constants layout.
        // NOTE: In Vulkan, push constant ranges are a uniform memory block, that is accessed at different offsets from different stages. We thus need to iterate 
        //       the ranges and potentially create new ones, where there's an overlap. We assume that the first range starts at offset 0x00. The overall size is
        //       obtained by the maximum sum of offset and size over all ranges. In between, there can be multiple "partitions" that may be accessed from different
        //       shader stages.
        std::ranges::sort(pushConstantRanges, [](const auto& lhs, const auto& rhs) { return lhs.offset <= rhs.offset; });

        auto pushConstants = [](Array<PushConstantRangeInfo> pushConstantRanges) -> std::generator<UniquePtr<VulkanPushConstantsRange>> {
            while (!pushConstantRanges.empty())
            {
                // Get the first range and remove it.
                auto range = pushConstantRanges.front();
                pushConstantRanges.erase(pushConstantRanges.begin());

                // Check if the next range does not overlap - this is the most straightforward case, where we simply yield a 1-1 mapping between ranges and stages.
                if (pushConstantRanges.empty() || pushConstantRanges.front().offset >= range.offset + range.size)
                {
                    co_yield makeUnique<VulkanPushConstantsRange>(range.stage, range.offset, range.size, 0, 0);
                    continue;
                }

                // Now we need to remove all ranges until we find the first one again, that does no longer overlap.
                UInt32 lastEnd = range.offset + range.size;
                auto overlaps = pushConstantRanges 
                    | std::views::take_while([&lastEnd](const auto& r) { 
                            if (lastEnd <= r.offset)
                                return false;

                            lastEnd = r.offset + r.size;
                            return true;
                        })
                    | std::ranges::to<std::vector>();

                pushConstantRanges.erase(pushConstantRanges.begin(), pushConstantRanges.begin() + static_cast<decltype(pushConstantRanges)::difference_type>(overlaps.size()));

                // Next, we need to resolve the overlaps. The idea is to walk through the address space incrementally. With each step, we evaluate the size of the 
                // overlapping region, as well as the affected shader stages. We keep track of the offset and yield a new range at each step.
                overlaps.insert(overlaps.begin(), range);

                while (!overlaps.empty())
                {
                    UInt32 offset = overlaps.front().offset;
                    ShaderStage stageMask = overlaps.front().stage;
                    UInt32 size = 0u;

                    // Search for the next overlap begin.
                    for (auto& r : overlaps)
                    {
                        // Get the overlap size.
                        size = r.offset - offset;

                        // If the overlap size is 0, it means that the range starts at exactly the same position as the last one, so we need to include it into the range.
                        if (size > 0)
                            break;
                        else
                        {
                            stageMask |= r.stage;
                            continue;
                        }
                    }

                    // If the size is 0, all overlaps start at the same offset, so we now need to find the smallest size.
                    if (size == 0)
                        size = std::ranges::min(overlaps | std::views::transform([](const auto& r) { return r.size; }));

                    // Yield another range.
                    co_yield makeUnique<VulkanPushConstantsRange>(stageMask, offset, size, 0, 0);

                    // Increase the offset of each overlapping range by the size and remove the ones, where the remaining size gets 0.
                    std::ranges::for_each(overlaps, [&size](auto& r) { r.offset += size; r.size -= size; });
                    auto [from, to] = std::ranges::remove_if(overlaps, [](const auto& r) { return r.size == 0; });

                    overlaps.erase(from, to);
                }
            }
        }(std::move(pushConstantRanges)) | std::ranges::to<Array<UniquePtr<VulkanPushConstantsRange>>>();

        auto overallSize = pushConstants.empty() ? 0u : std::ranges::max(pushConstants | std::views::transform([](const auto& r) { return r->offset() + r->size(); }));
        auto pushConstantsLayout = makeUnique<VulkanPushConstantsLayout>(pushConstants | std::views::as_rvalue, overallSize);

        // Return the pipeline layout.
        return VulkanPipelineLayout::create(*m_device, std::move(descriptorSets), std::move(pushConstantsLayout), directlyAccessResourceHeap, directlyAccessSamplerHeap);
    }
};

// ------------------------------------------------------------------------------------------------
// Interface.
// ------------------------------------------------------------------------------------------------

VulkanShaderProgram::VulkanShaderProgram(const VulkanDevice& device, Enumerable<UniquePtr<VulkanShaderModule>>&& modules) :
    m_impl(device, std::move(modules))
{
    m_impl->validate();
}

VulkanShaderProgram::VulkanShaderProgram(const VulkanDevice& device) :
    m_impl(device)
{
}

VulkanShaderProgram::~VulkanShaderProgram() noexcept = default;

const Array<UniquePtr<const VulkanShaderModule>>& VulkanShaderProgram::modules() const noexcept
{
    return m_impl->m_modules;
}

SharedPtr<VulkanPipelineLayout> VulkanShaderProgram::reflectPipelineLayout(Enumerable<PipelineBindingHint> hints) const
{
    return m_impl->reflectPipelineLayout(std::move(hints));
}

#if defined(LITEFX_BUILD_DEFINE_BUILDERS)
// ------------------------------------------------------------------------------------------------
// Shader program builder shared interface.
// ------------------------------------------------------------------------------------------------

VulkanShaderProgramBuilder::VulkanShaderProgramBuilder(const VulkanDevice& device) :
    ShaderProgramBuilder(VulkanShaderProgram::create(device))
{
}

VulkanShaderProgramBuilder::~VulkanShaderProgramBuilder() noexcept = default;

void VulkanShaderProgramBuilder::build()
{
    this->instance()->m_impl->m_modules = this->state().modules
        | std::views::as_rvalue
        | std::views::transform([](auto&& module) -> UniquePtr<const VulkanShaderModule> { return std::forward<decltype(module)>(module); })
        | std::ranges::to<std::vector>();
    this->instance()->m_impl->validate();
}

UniquePtr<VulkanShaderModule> VulkanShaderProgramBuilder::makeShaderModule(ShaderStage type, const String& fileName, const String& entryPoint, const Optional<DescriptorBindingPoint>& shaderLocalDescriptor)
{
    return makeUnique<VulkanShaderModule>(*this->instance()->m_impl->m_device, type, fileName, entryPoint, shaderLocalDescriptor);
}

UniquePtr<VulkanShaderModule> VulkanShaderProgramBuilder::makeShaderModule(ShaderStage type, std::istream& stream, const String& name, const String& entryPoint, const Optional<DescriptorBindingPoint>& shaderLocalDescriptor)
{
    return makeUnique<VulkanShaderModule>(*this->instance()->m_impl->m_device, type, stream, name, entryPoint, shaderLocalDescriptor);
}
#endif // defined(LITEFX_BUILD_DEFINE_BUILDERS)