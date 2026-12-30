#include "VulkanPipeline.h"

#include "VulkanCommon.h"

#include <iterator>

namespace Quest
{
    Ref<VulkanGraphicsPipeline> VulkanGraphicsPipeline::Create(const VulkanContext& context,
                                                               const GraphicsPipelineDesc& desc)
    {
        Ref<VulkanGraphicsPipeline> pipeline(new VulkanGraphicsPipeline(context));

        // Empty until shaders take parameters
        const VkPipelineLayoutCreateInfo layoutInfo {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        };
        if (!QUEST_VK_CHECK(vkCreatePipelineLayout(context.device, &layoutInfo, nullptr, &pipeline->m_Layout)))
            return nullptr;

        const VkShaderModuleCreateInfo moduleInfo {
            .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
            .codeSize = desc.shaderCode.size(),
            .pCode = reinterpret_cast<const uint32_t*>(desc.shaderCode.data()),
        };
        VkShaderModule shaderModule = VK_NULL_HANDLE;
        if (!QUEST_VK_CHECK(vkCreateShaderModule(context.device, &moduleInfo, nullptr, &shaderModule)))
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

        // Empty because the vertex shader makes its own vertices
        const VkPipelineVertexInputStateCreateInfo vertexInput {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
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

        // No blending, so new colors replace old ones
        const VkPipelineColorBlendAttachmentState blendAttachment {
            .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
                              VK_COLOR_COMPONENT_A_BIT,
        };
        const VkPipelineColorBlendStateCreateInfo blend {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
            .attachmentCount = 1,
            .pAttachments = &blendAttachment,
        };

        // Dynamic rendering needs the formats up front, instead of a VkRenderPass
        const VkFormat colorFormat = FormatToVulkan(desc.colorFormat);
        const VkPipelineRenderingCreateInfo renderingInfo {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
            .colorAttachmentCount = 1,
            .pColorAttachmentFormats = &colorFormat,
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
            .pColorBlendState = &blend,
            .pDynamicState = &dynamicState,
            .layout = pipeline->m_Layout,
        };
        const bool created = QUEST_VK_CHECK(vkCreateGraphicsPipelines(context.device, VK_NULL_HANDLE, 1, &pipelineInfo,
                                                                      nullptr, &pipeline->m_Pipeline));

        // The pipeline has its own copy of the shaders now
        vkDestroyShaderModule(context.device, shaderModule, nullptr);

        if (!created)
            return nullptr;
        return pipeline;
    }

    VulkanGraphicsPipeline::~VulkanGraphicsPipeline()
    {
        vkDestroyPipeline(m_Context.device, m_Pipeline, nullptr);
        vkDestroyPipelineLayout(m_Context.device, m_Layout, nullptr);
    }
}