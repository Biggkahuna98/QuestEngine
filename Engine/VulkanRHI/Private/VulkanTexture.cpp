#include "VulkanTexture.h"

namespace Quest
{
    VulkanTexture::VulkanTexture(const VulkanContext& context, VkImage image, VkFormat format, const TextureDesc& desc, TextureState restingState)
        : m_Context(context), m_Desc(desc), m_RestingState(restingState), m_Image(image)
    {
        const VkImageViewCreateInfo viewInfo {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = image,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = format,
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .levelCount = 1,
                .layerCount = 1,
            },
        };
        QUEST_VK_CHECK(vkCreateImageView(m_Context.device, &viewInfo, nullptr, &m_View));
    }

    VulkanTexture::~VulkanTexture()
    {
        vkDestroyImageView(m_Context.device, m_View, nullptr);
    }
}