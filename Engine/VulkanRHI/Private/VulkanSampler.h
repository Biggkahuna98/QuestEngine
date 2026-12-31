#pragma once

#include "VulkanContext.h"

#include <Quest/RHI/Sampler.h>

namespace Quest
{
    class VulkanSampler final : public Sampler
    {
    public:
        // Returns nullptr on failure
        static Ref<VulkanSampler> Create(const VulkanContext& context, const SamplerDesc& desc);
        ~VulkanSampler() override;

        VkSampler GetSampler() const { return m_Sampler; }

    private:
        explicit VulkanSampler(const VulkanContext& context) : m_Context(context) {}

        const VulkanContext& m_Context;
        VkSampler m_Sampler = VK_NULL_HANDLE;
    };
}