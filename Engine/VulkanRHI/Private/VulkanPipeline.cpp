#include "VulkanPipeline.h"

#include <algorithm>
#include <iterator>

namespace Quest
{
    namespace
    {
        VkShaderModule CreateShaderModule(const VulkanContext& context, std::span<const std::byte> code)
        {
            const VkShaderModuleCreateInfo moduleInfo {
                .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
                .codeSize = code.size(),
                .pCode = reinterpret_cast<const uint32_t*>(code.data()),
            };
            VkShaderModule shaderModule = VK_NULL_HANDLE;
            QUEST_VK_CHECK(vkCreateShaderModule(context.device, &moduleInfo, nullptr, &shaderModule));
            return shaderModule;
        }
    }

    VkDescriptorType BindingTypeToVulkan(BindingType type)
    {
        switch (type)
        {
            case BindingType::ConstantBuffer: return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            case BindingType::StructuredBuffer: return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            case BindingType::RWStructuredBuffer: return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            case BindingType::Texture: return VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
            case BindingType::RWTexture: return VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
            case BindingType::Sampler: return VK_DESCRIPTOR_TYPE_SAMPLER;
            case BindingType::None: break;
        }
        return VK_DESCRIPTOR_TYPE_MAX_ENUM;
    }

    VulkanPipeline::~VulkanPipeline()
    {
        vkDestroyPipeline(context.device, pipeline, nullptr);
        vkDestroyPipelineLayout(context.device, layout, nullptr);
        vkDestroyDescriptorSetLayout(context.device, setLayout, nullptr);
    }

    bool VulkanPipeline::CreateLayout(const BindingTypes& bindingTypes)
    {
        bindings = bindingTypes;

        StaticVector<VkDescriptorSetLayoutBinding, MaxBindings> layoutBindings;
        for (uint32_t i = 0; i < bindings.size(); i++)
        {
            if (bindings[i] == BindingType::None)
                continue;

            layoutBindings.push_back({
                .binding = i,
                .descriptorType = BindingTypeToVulkan(bindings[i]),
                .descriptorCount = 1,
                .stageFlags = VK_SHADER_STAGE_ALL,
            });
        }

        // Push descriptors are recorded straight into the command buffer, so there are no pools or sets to manage
        const VkDescriptorSetLayoutCreateInfo setLayoutInfo {
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT,
            .bindingCount = layoutBindings.size(),
            .pBindings = layoutBindings.data(),
        };
        if (!QUEST_VK_CHECK(vkCreateDescriptorSetLayout(context.device, &setLayoutInfo, nullptr, &setLayout)))
            return false;

        const VkPushConstantRange pushConstantRange {.stageFlags = VK_SHADER_STAGE_ALL, .size = MaxPushConstantSize};
        const VkPipelineLayoutCreateInfo layoutInfo {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
            .setLayoutCount = 1,
            .pSetLayouts = &setLayout,
            .pushConstantRangeCount = 1,
            .pPushConstantRanges = &pushConstantRange,
        };
        return QUEST_VK_CHECK(vkCreatePipelineLayout(context.device, &layoutInfo, nullptr, &layout));
    }

    void VulkanPipeline::SetDebugName(const std::string& name) const
    {
        context.SetDebugName(VK_OBJECT_TYPE_PIPELINE, pipeline, name);
        context.SetDebugName(VK_OBJECT_TYPE_PIPELINE_LAYOUT, layout, name);
        context.SetDebugName(VK_OBJECT_TYPE_DESCRIPTOR_SET_LAYOUT, setLayout, name);
    }

    Ref<VulkanGraphicsPipeline> VulkanGraphicsPipeline::Create(const VulkanContext& context,
                                                               const GraphicsPipelineDesc& desc)
    {
        // Writes need barriers, and Vulkan doesn't allow those between draws
        if (std::ranges::contains(desc.bindings, BindingType::RWStructuredBuffer) ||
            std::ranges::contains(desc.bindings, BindingType::RWTexture))
        {
            QUEST_ERROR(LogVulkan, "Only compute pipelines can have RW bindings");
            return nullptr;
        }

        Ref<VulkanGraphicsPipeline> pipeline(new VulkanGraphicsPipeline(context));
        if (!pipeline->m_Pipeline.CreateLayout(desc.bindings))
            return nullptr;

        const VkShaderModule shaderModule = CreateShaderModule(context, desc.shaderCode);
        if (!shaderModule)
            return nullptr;

        const VkPipelineShaderStageCreateInfo stages[] = {
            {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                .stage = VK_SHADER_STAGE_VERTEX_BIT,
                .module = shaderModule,
                .pName = desc.vertexEntry,
            },
            {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
                .module = shaderModule,
                .pName = desc.fragmentEntry,
            },
        };

        StaticVector<VkVertexInputBindingDescription, MaxVertexBuffers> vertexBuffers;
        for (uint32_t i = 0; i < desc.vertexBuffers.size(); i++)
        {
            const VertexBufferLayout& buffer = desc.vertexBuffers[i];
            vertexBuffers.push_back({
                .binding = i,
                .stride = buffer.stride,
                .inputRate = buffer.perInstance ? VK_VERTEX_INPUT_RATE_INSTANCE : VK_VERTEX_INPUT_RATE_VERTEX,
            });
        }

        StaticVector<VkVertexInputAttributeDescription, MaxVertexAttributes> attributes;
        for (uint32_t i = 0; i < desc.vertexAttributes.size(); i++)
        {
            const VertexAttribute& attribute = desc.vertexAttributes[i];
            attributes.push_back({
                .location = i,
                .binding = attribute.buffer,
                .format = FormatToVulkan(attribute.format),
                .offset = attribute.offset,
            });
        }

        const VkPipelineVertexInputStateCreateInfo vertexInput {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
            .vertexBindingDescriptionCount = vertexBuffers.size(),
            .pVertexBindingDescriptions = vertexBuffers.data(),
            .vertexAttributeDescriptionCount = attributes.size(),
            .pVertexAttributeDescriptions = attributes.data(),
        };

        const VkPipelineInputAssemblyStateCreateInfo inputAssembly {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
            .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        };

        // BeginRendering sets the actual viewport and scissor
        const VkPipelineViewportStateCreateInfo viewport {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
            .viewportCount = 1,
            .scissorCount = 1,
        };
        const VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        const VkPipelineDynamicStateCreateInfo dynamicState {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
            .dynamicStateCount = static_cast<uint32_t>(std::size(dynamicStates)),
            .pDynamicStates = dynamicStates,
        };

        const VkPipelineRasterizationStateCreateInfo rasterization {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
            .polygonMode = VK_POLYGON_MODE_FILL,
            .cullMode = VK_CULL_MODE_NONE,
            .lineWidth = 1.0f,
        };

        const VkPipelineMultisampleStateCreateInfo multisample {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
            .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        };

        const bool hasDepth = desc.depthFormat != Format::Unknown;
        const VkPipelineDepthStencilStateCreateInfo depthStencil {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
            .depthTestEnable = hasDepth,
            .depthWriteEnable = hasDepth && desc.depthWrite,
            .depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL,
        };

        // Dynamic rendering needs the formats up front, instead of a VkRenderPass
        StaticVector<VkFormat, MaxColorTargets> colorFormats;
        StaticVector<VkPipelineColorBlendAttachmentState, MaxColorTargets> blendAttachments;
        for (const Format format : desc.colorFormats)
        {
            colorFormats.push_back(FormatToVulkan(format));

            // No blending, so new colors replace old ones
            blendAttachments.push_back({
                .blendEnable = desc.blendMode == BlendMode::Alpha,
                .srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA,
                .dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                .colorBlendOp = VK_BLEND_OP_ADD,
                .srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE,
                .dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA,
                .alphaBlendOp = VK_BLEND_OP_ADD,
                .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
                                  VK_COLOR_COMPONENT_A_BIT,
            });
        }

        const VkPipelineColorBlendStateCreateInfo blend {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
            .attachmentCount = blendAttachments.size(),
            .pAttachments = blendAttachments.data(),
        };
        const VkPipelineRenderingCreateInfo renderingInfo {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
            .colorAttachmentCount = colorFormats.size(),
            .pColorAttachmentFormats = colorFormats.data(),
            .depthAttachmentFormat = FormatToVulkan(desc.depthFormat),
        };

        const VkGraphicsPipelineCreateInfo pipelineInfo {
            .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
            .pNext = &renderingInfo,
            .stageCount = static_cast<uint32_t>(std::size(stages)),
            .pStages = stages,
            .pVertexInputState = &vertexInput,
            .pInputAssemblyState = &inputAssembly,
            .pViewportState = &viewport,
            .pRasterizationState = &rasterization,
            .pMultisampleState = &multisample,
            .pDepthStencilState = &depthStencil,
            .pColorBlendState = &blend,
            .pDynamicState = &dynamicState,
            .layout = pipeline->m_Pipeline.layout,
        };
        const bool created = QUEST_VK_CHECK(vkCreateGraphicsPipelines(context.device, VK_NULL_HANDLE, 1, &pipelineInfo,
                                                                      nullptr, &pipeline->m_Pipeline.pipeline));

        // The pipeline has its own copy of the shaders now
        vkDestroyShaderModule(context.device, shaderModule, nullptr);

        if (!created)
            return nullptr;

        pipeline->m_Pipeline.SetDebugName(desc.debugName);
        return pipeline;
    }

    Ref<VulkanComputePipeline> VulkanComputePipeline::Create(const VulkanContext& context,
                                                             const ComputePipelineDesc& desc)
    {
        Ref<VulkanComputePipeline> pipeline(new VulkanComputePipeline(context));
        if (!pipeline->m_Pipeline.CreateLayout(desc.bindings))
            return nullptr;

        const VkShaderModule shaderModule = CreateShaderModule(context, desc.shaderCode);
        if (!shaderModule)
            return nullptr;

        const VkComputePipelineCreateInfo pipelineInfo {
            .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
            .stage = {
                .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                .stage = VK_SHADER_STAGE_COMPUTE_BIT,
                .module = shaderModule,
                .pName = desc.entry,
            },
            .layout = pipeline->m_Pipeline.layout,
        };
        const bool created = QUEST_VK_CHECK(vkCreateComputePipelines(context.device, VK_NULL_HANDLE, 1, &pipelineInfo,
                                                                     nullptr, &pipeline->m_Pipeline.pipeline));
        vkDestroyShaderModule(context.device, shaderModule, nullptr);

        if (!created)
            return nullptr;

        pipeline->m_Pipeline.SetDebugName(desc.debugName);
        return pipeline;
    }
}