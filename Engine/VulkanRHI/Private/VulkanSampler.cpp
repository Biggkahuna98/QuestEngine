#include "VulkanSampler.h"

namespace Quest
{
    Ref<VulkanSampler> VulkanSampler::Create(const VulkanContext& context, const SamplerDesc& desc)
    {
        Ref<VulkanSampler> sampler(new VulkanSampler(context));

        const bool linear = desc.filter == Filter::Linear;
        const VkFilter filter = linear ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
        const VkSamplerAddressMode addressMode = desc.addressMode == AddressMode::Repeat
            ? VK_SAMPLER_ADDRESS_MODE_REPEAT
            : VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;

        const VkSamplerCreateInfo samplerInfo {
            .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
            .magFilter = filter,
            .minFilter = filter,
            .mipmapMode = linear ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST,
            .addressModeU = addressMode,
            .addressModeV = addressMode,
            .addressModeW = addressMode,
            .maxLod = VK_LOD_CLAMP_NONE,
        };
        if (!QUEST_VK_CHECK(vkCreateSampler(context.device, &samplerInfo, nullptr, &sampler->m_Sampler)))
            return nullptr;

        context.SetDebugName(VK_OBJECT_TYPE_SAMPLER, sampler->m_Sampler, desc.debugName);
        return sampler;
    }

    VulkanSampler::~VulkanSampler()
    {
        vkDestroySampler(m_Context.device, m_Sampler, nullptr);
    }
}