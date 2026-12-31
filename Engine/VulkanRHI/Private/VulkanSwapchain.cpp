#include "VulkanSwapchain.h"

#include <Quest/Platform/Vulkan.h>

#include <algorithm>
#include <format>
#include <utility>

namespace Quest
{
    namespace
    {
        constexpr VkSemaphoreCreateInfo SemaphoreInfo {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        };

        constexpr VkColorSpaceKHR ColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    }

    std::unique_ptr<VulkanSwapchain> VulkanSwapchain::Create(const VulkanContext& context, VulkanQueue& queue,
                                                             const Window& window)
    {
        std::unique_ptr<VulkanSwapchain> swapchain(new VulkanSwapchain(context, queue, window));

        swapchain->m_Surface = CreateVulkanSurface(window, context.instance);
        if (!swapchain->m_Surface)
            return nullptr;

        VkBool32 canPresent = VK_FALSE;
        if (!QUEST_VK_CHECK(vkGetPhysicalDeviceSurfaceSupportKHR(context.physicalDevice, context.graphicsQueueFamily,
                                                                 swapchain->m_Surface, &canPresent)))
            return nullptr;
        if (!canPresent)
        {
            QUEST_ERROR(LogVulkan, "{} can't present to this window", context.deviceProperties.deviceName);
            return nullptr;
        }

        if (!swapchain->PickFormat())
            return nullptr;

        for (size_t i = 0; i < swapchain->m_Frames.size(); i++)
        {
            VkSemaphore& semaphore = swapchain->m_Frames[i].imageAcquired;
            if (!QUEST_VK_CHECK(vkCreateSemaphore(context.device, &SemaphoreInfo, nullptr, &semaphore)))
                return nullptr;
            context.SetDebugName(VK_OBJECT_TYPE_SEMAPHORE, semaphore, std::format("Image Acquired {}", i));
        }

        // The first AcquireNextTexture creates the VkSwapchainKHR
        return swapchain;
    }

    VulkanSwapchain::~VulkanSwapchain()
    {
        m_Queue.WaitIdle();

        DestroyImages();
        for (const Frame& frame : m_Frames)
            vkDestroySemaphore(m_Context.device, frame.imageAcquired, nullptr);

        vkDestroySwapchainKHR(m_Context.device, m_Swapchain, nullptr);
        vkDestroySurfaceKHR(m_Context.instance, m_Surface, nullptr);
    }

    Texture* VulkanSwapchain::AcquireNextTexture()
    {
        // Not every OS reports a resize through Vulkan, so check the window too
        if (m_NeedsRecreate || m_Window.GetSize() != m_WindowSize)
        {
            if (!Recreate())
                return nullptr;
        }

        // Stops the CPU from getting too far ahead, and makes imageAcquired safe to reuse
        Frame& frame = m_Frames[m_FrameIndex];
        m_Queue.Wait(frame.submissionId);

        const VkResult result = vkAcquireNextImageKHR(m_Context.device, m_Swapchain, UINT64_MAX, frame.imageAcquired,
                                                      VK_NULL_HANDLE, &m_ImageIndex);
        if (result == VK_ERROR_OUT_OF_DATE_KHR)
        {
            m_NeedsRecreate = true;
            return nullptr;
        }

        // Suboptimal still gives us an image, so use it and recreate next time
        if (result == VK_SUBOPTIMAL_KHR)
            m_NeedsRecreate = true;
        else if (!CheckVulkan(result, "vkAcquireNextImageKHR"))
            return nullptr;

        m_Queue.WaitInNextSubmit(frame.imageAcquired, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);
        return m_Textures[m_ImageIndex].Get();
    }

    void VulkanSwapchain::Present()
    {
        // Signals once everything submitted before it has finished
        const VkSemaphore renderFinished = m_RenderFinished[m_ImageIndex];
        m_Frames[m_FrameIndex].submissionId = m_Queue.Submit(nullptr, renderFinished);
        m_FrameIndex = (m_FrameIndex + 1) % MaxFramesInFlight;

        const VkPresentInfoKHR presentInfo {
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &renderFinished,
            .swapchainCount = 1,
            .pSwapchains = &m_Swapchain,
            .pImageIndices = &m_ImageIndex,
        };
        const VkResult result = vkQueuePresentKHR(m_Context.graphicsQueue, &presentInfo);
        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
            m_NeedsRecreate = true;
        else
            CheckVulkan(result, "vkQueuePresentKHR");
    }

    bool VulkanSwapchain::Recreate()
    {
        m_NeedsRecreate = true;

        VkSurfaceCapabilitiesKHR capabilities;
        if (!QUEST_VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_Context.physicalDevice, m_Surface,
                                                                      &capabilities)))
            return false;

        // This special value means that we choose the size, as on Wayland
        const WindowSize windowSize = m_Window.GetSize();
        VkExtent2D extent = capabilities.currentExtent;
        if (extent.width == UINT32_MAX)
        {
            extent.width = std::clamp(static_cast<uint32_t>(windowSize.width), capabilities.minImageExtent.width,
                                      capabilities.maxImageExtent.width);
            extent.height = std::clamp(static_cast<uint32_t>(windowSize.height), capabilities.minImageExtent.height,
                                       capabilities.maxImageExtent.height);
        }

        // Minimized
        if (extent.width == 0 || extent.height == 0)
            return false;

        // One more than the minimum, so we don't have to wait for the driver. A maximum of 0 means no limit.
        uint32_t imageCount = capabilities.minImageCount + 1;
        if (capabilities.maxImageCount > 0)
            imageCount = std::min(imageCount, capabilities.maxImageCount);

        m_Queue.WaitIdle();
        DestroyImages();

        const VkFormat format = FormatToVulkan(m_Format);
        const VkSwapchainKHR oldSwapchain = m_Swapchain;
        const VkSwapchainCreateInfoKHR swapchainInfo {
            .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
            .surface = m_Surface,
            .minImageCount = imageCount,
            .imageFormat = format,
            .imageColorSpace = ColorSpace,
            .imageExtent = extent,
            .imageArrayLayers = 1,
            .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
            .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .preTransform = capabilities.currentTransform,
            .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
            .presentMode = VK_PRESENT_MODE_FIFO_KHR,
            .clipped = VK_TRUE,
            .oldSwapchain = oldSwapchain,
        };

        m_Swapchain = VK_NULL_HANDLE;
        const bool created = QUEST_VK_CHECK(vkCreateSwapchainKHR(m_Context.device, &swapchainInfo, nullptr, &m_Swapchain));
        vkDestroySwapchainKHR(m_Context.device, oldSwapchain, nullptr);
        if (!created)
            return false;

        for (VkImage image : EnumerateVulkan<VkImage>(vkGetSwapchainImagesKHR, m_Context.device, m_Swapchain))
        {
            const size_t index = m_Textures.size();
            const TextureDesc desc {
                .debugName = std::format("Back Buffer {}", index),
                .width = extent.width,
                .height = extent.height,
                .format = m_Format,
                .usage = TextureUsage::RenderTarget,
            };
            Ref<VulkanTexture> texture = VulkanTexture::Wrap(m_Context, desc, image, TextureState::Present);
            if (!texture)
                return false;
            m_Textures.push_back(std::move(texture));

            VkSemaphore& semaphore = m_RenderFinished.emplace_back(VK_NULL_HANDLE);
            if (QUEST_VK_CHECK(vkCreateSemaphore(m_Context.device, &SemaphoreInfo, nullptr, &semaphore)))
                m_Context.SetDebugName(VK_OBJECT_TYPE_SEMAPHORE, semaphore, std::format("Render Finished {}", index));
        }

        QUEST_INFO(LogVulkan, "Created swapchain ({}x{}, {} images, {})", extent.width, extent.height,
                   m_Textures.size(), string_VkFormat(format));

        m_WindowSize = windowSize;
        m_NeedsRecreate = false;
        return true;
    }

    void VulkanSwapchain::DestroyImages()
    {
        // The swapchain owns the images, so this only destroys their views
        m_Textures.clear();

        for (VkSemaphore semaphore : m_RenderFinished)
            vkDestroySemaphore(m_Context.device, semaphore, nullptr);
        m_RenderFinished.clear();
    }

    bool VulkanSwapchain::PickFormat()
    {
        const auto surfaceFormats =
            EnumerateVulkan<VkSurfaceFormatKHR>(vkGetPhysicalDeviceSurfaceFormatsKHR, m_Context.physicalDevice, m_Surface);

        for (const Format format : {Format::BGRA8Srgb, Format::RGBA8Srgb})
        {
            for (const VkSurfaceFormatKHR& surfaceFormat : surfaceFormats)
            {
                if (surfaceFormat.format == FormatToVulkan(format) && surfaceFormat.colorSpace == ColorSpace)
                {
                    m_Format = format;
                    return true;
                }
            }
        }

        QUEST_ERROR(LogVulkan, "The window doesn't support an sRGB format");
        return false;
    }
}