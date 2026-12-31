#pragma once

#include "VulkanCommon.h"
#include <vk_mem_alloc.h>

#include <memory>

namespace Quest
{
    struct VulkanContext
    {
        // Nullptr on failure
        static std::unique_ptr<VulkanContext> Create();
        ~VulkanContext();

        VulkanContext(const VulkanContext&) = delete;
        VulkanContext& operator=(const VulkanContext&) = delete;

        VkInstance instance = VK_NULL_HANDLE;
        VkDebugUtilsMessengerEXT debugMessenger = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        VkPhysicalDeviceProperties deviceProperties{};
        VkDevice device = VK_NULL_HANDLE;
        VkQueue graphicsQueue = VK_NULL_HANDLE;
        uint32_t graphicsQueueFamily = 0;
        VmaAllocator allocator = VK_NULL_HANDLE;

    private:
        VulkanContext() = default;

        bool CreateInstance();
        bool PickPhysicalDevice();
        bool CreateDevice();
        bool CreateAllocator();
    };
}