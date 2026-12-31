#include "VulkanTexture.h"

namespace Quest
{
    namespace
    {
        VkImageUsageFlags UsageToVulkan(TextureUsage usage)
        {
            // Any texture can be uploaded to
            VkImageUsageFlags flags = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
            if (HasFlag(usage, TextureUsage::Sampled))
                flags |= VK_IMAGE_USAGE_SAMPLED_BIT;
            if (HasFlag(usage, TextureUsage::Storage))
                flags |= VK_IMAGE_USAGE_STORAGE_BIT;
            if (HasFlag(usage, TextureUsage::RenderTarget))
                flags |= VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
            if (HasFlag(usage, TextureUsage::DepthTarget))
                flags |= VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
            return flags;
        }

        VkImageAspectFlags GetFormatAspects(Format format)
        {
            switch (format)
            {
                case Format::D16Unorm:
                case Format::D32Float:
                    return VK_IMAGE_ASPECT_DEPTH_BIT;
                case Format::D24UnormS8Uint:
                case Format::D32FloatS8Uint:
                    return VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;
                default:
                    return VK_IMAGE_ASPECT_COLOR_BIT;
            }
        }

        TextureState PickRestingState(TextureUsage usage)
        {
            if (HasFlag(usage, TextureUsage::Sampled))
                return TextureState::ShaderRead;
            if (HasFlag(usage, TextureUsage::Storage))
                return TextureState::ShaderWrite;
            if (HasFlag(usage, TextureUsage::DepthTarget))
                return TextureState::DepthTarget;
            return TextureState::RenderTarget;
        }
    }

    VulkanTexture::VulkanTexture(const VulkanContext& context, const TextureDesc& desc, TextureState restingState)
        : m_Context(context), m_Desc(desc), m_RestingState(restingState), m_Aspects(GetFormatAspects(desc.format))
    {
    }

    Ref<VulkanTexture> VulkanTexture::Create(const VulkanContext& context, const TextureDesc& desc)
    {
        // Render targets and RWTextures need a view of a single mip, and there is only one view
        if (desc.mipLevels > 1 && desc.usage != TextureUsage::Sampled)
        {
            QUEST_ERROR(LogVulkan, "Only textures with just the Sampled usage can have mips");
            return nullptr;
        }

        Ref<VulkanTexture> texture(new VulkanTexture(context, desc, PickRestingState(desc.usage)));

        const VkImageCreateInfo imageInfo {
            .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
            .imageType = VK_IMAGE_TYPE_2D,
            .format = FormatToVulkan(desc.format),
            .extent = {desc.width, desc.height, 1},
            .mipLevels = desc.mipLevels,
            .arrayLayers = 1,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .tiling = VK_IMAGE_TILING_OPTIMAL,
            .usage = UsageToVulkan(desc.usage),
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        };
        const VmaAllocationCreateInfo allocationInfo {.usage = VMA_MEMORY_USAGE_AUTO};
        if (!QUEST_VK_CHECK(vmaCreateImage(context.allocator, &imageInfo, &allocationInfo, &texture->m_Image,
                                           &texture->m_Allocation, nullptr)))
            return nullptr;
        vmaSetAllocationName(context.allocator, texture->m_Allocation, desc.debugName.c_str());

        if (!texture->CreateView())
            return nullptr;
        return texture;
    }

    Ref<VulkanTexture> VulkanTexture::Wrap(const VulkanContext& context, const TextureDesc& desc, VkImage image,
                                           TextureState restingState)
    {
        Ref<VulkanTexture> texture(new VulkanTexture(context, desc, restingState));
        texture->m_Image = image;
        if (!texture->CreateView())
            return nullptr;
        return texture;
    }

    VulkanTexture::~VulkanTexture()
    {
        vkDestroyImageView(m_Context.device, m_View, nullptr);
        if (m_Allocation)
            vmaDestroyImage(m_Context.allocator, m_Image, m_Allocation);
    }

    bool VulkanTexture::CreateView()
    {
        const VkImageViewCreateInfo viewInfo {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = m_Image,
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = FormatToVulkan(m_Desc.format),
            .subresourceRange = {
                // Shaders can't read depth and stencil through the same view
                .aspectMask = m_Aspects & ~static_cast<VkImageAspectFlags>(VK_IMAGE_ASPECT_STENCIL_BIT),
                .levelCount = VK_REMAINING_MIP_LEVELS,
                .layerCount = VK_REMAINING_ARRAY_LAYERS,
            },
        };
        if (!QUEST_VK_CHECK(vkCreateImageView(m_Context.device, &viewInfo, nullptr, &m_View)))
            return false;

        m_Context.SetDebugName(VK_OBJECT_TYPE_IMAGE, m_Image, m_Desc.debugName);
        m_Context.SetDebugName(VK_OBJECT_TYPE_IMAGE_VIEW, m_View, m_Desc.debugName);
        return true;
    }
}