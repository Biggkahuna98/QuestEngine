#pragma once

#include "VulkanContext.h"

#include <Quest/RHI/Pipeline.h>

namespace Quest
{
    // The parts that graphics and compute pipelines share
    struct VulkanPipeline
    {
        VulkanPipeline(const VulkanContext& context, VkPipelineBindPoint bindPoint)
            : context(context), bindPoint(bindPoint)
        {
        }
        ~VulkanPipeline();

        VulkanPipeline(const VulkanPipeline&) = delete;
        VulkanPipeline& operator=(const VulkanPipeline&) = delete;

        bool CreateLayout(const BindingTypes& bindingTypes);
        void SetDebugName(const std::string& name) const;

        const VulkanContext& context;
        VkPipelineBindPoint bindPoint;
        BindingTypes bindings;
        VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
        VkPipelineLayout layout = VK_NULL_HANDLE;
        VkPipeline pipeline = VK_NULL_HANDLE;
    };

    class VulkanGraphicsPipeline final : public GraphicsPipeline
    {
    public:
        // Returns nullptr on failure
        static Ref<VulkanGraphicsPipeline> Create(const VulkanContext& context, const GraphicsPipelineDesc& desc);

        const VulkanPipeline& Get() const { return m_Pipeline; }

    private:
        explicit VulkanGraphicsPipeline(const VulkanContext& context)
            : m_Pipeline(context, VK_PIPELINE_BIND_POINT_GRAPHICS)
        {
        }

        VulkanPipeline m_Pipeline;
    };

    class VulkanComputePipeline final : public ComputePipeline
    {
    public:
        // Returns nullptr on failure
        static Ref<VulkanComputePipeline> Create(const VulkanContext& context, const ComputePipelineDesc& desc);

        const VulkanPipeline& Get() const { return m_Pipeline; }

    private:
        explicit VulkanComputePipeline(const VulkanContext& context)
            : m_Pipeline(context, VK_PIPELINE_BIND_POINT_COMPUTE)
        {
        }

        VulkanPipeline m_Pipeline;
    };

    VkDescriptorType BindingTypeToVulkan(BindingType type);
}