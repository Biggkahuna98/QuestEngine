#pragma once

#include "VulkanContext.h"

#include <Quest/RHI/Texture.h>

namespace Quest
{
    class VulkanTexture final : public Texture
    {
    public:
        // Creates an image that this texture owns. Returns nullptr on failure.
        static Ref<VulkanTexture> Create(const VulkanContext& context, const TextureDesc& desc);

        // Wraps an image that something else owns, such as the swapchain. Returns nullptr on failure.
        static Ref<VulkanTexture> Wrap(const VulkanContext& context, const TextureDesc& desc, VkImage image,
                                       TextureState restingState);

        ~VulkanTexture() override;

        const TextureDesc& GetDesc() const override { return m_Desc; }

        VkImage GetImage() const { return m_Image; }
        VkImageView GetView() const { return m_View; }
        VkImageAspectFlags GetAspects() const { return m_Aspects; }

        // The state between command lists, and whenever nothing is writing to it
        TextureState GetRestingState() const { return m_RestingState; }

    private:
        VulkanTexture(const VulkanContext& context, const TextureDesc& desc, TextureState restingState);

        bool CreateView();

        const VulkanContext& m_Context;
        TextureDesc m_Desc;
        TextureState m_RestingState;
        VkImageAspectFlags m_Aspects;
        VkImage m_Image = VK_NULL_HANDLE;
        VmaAllocation m_Allocation = VK_NULL_HANDLE; // Null when something else owns the image
        VkImageView m_View = VK_NULL_HANDLE;
    };
}