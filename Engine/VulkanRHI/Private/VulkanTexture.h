#pragma once

#include "VulkanContext.h"

#include <Quest/RHI/Texture.h>

namespace Quest
{
    class VulkanTexture final : public Texture
    {
    public:
        // Wraps an image that something else owns, such as the swapchain
        VulkanTexture(const VulkanContext& context, VkImage image, VkFormat format, const TextureDesc& desc, TextureState restingState);
        ~VulkanTexture() override;

        const TextureDesc& GetDesc() const override { return m_Desc; }

        VkImage GetImage() const { return m_Image; }
        VkImageView GetView() const { return m_View; }

        TextureState GetRestingState() const { return m_RestingState; }

    private:
        const VulkanContext& m_Context;
        TextureDesc m_Desc;
        TextureState m_RestingState;
        VkImage m_Image = VK_NULL_HANDLE;
        VkImageView m_View = VK_NULL_HANDLE;
    };
}