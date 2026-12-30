#pragma once

#include "VulkanContext.h"

#include <Quest/RHI/Pipeline.h>

namespace Quest
{
    class VulkanGraphicsPipeline final : public GraphicsPipeline
    {
    public:
        // Returns nullptr on failure
        static Ref<VulkanGraphicsPipeline> Create(const VulkanContext& context, const GraphicsPipelineDesc& desc);
        ~VulkanGraphicsPipeline() override;

        VkPipeline GetPipeline() const { return m_Pipeline; }

    private:
        explicit VulkanGraphicsPipeline(const VulkanContext& context) : m_Context(context) {}

        const VulkanContext& m_Context;
        VkPipelineLayout m_Layout = VK_NULL_HANDLE;
        VkPipeline m_Pipeline = VK_NULL_HANDLE;
    };
}