#pragma once

#include "VulkanCommon.h"
#include <vk_mem_alloc.h>

#include <cstdint>
#include <memory>
#include <string>

namespace Quest
{
    struct VulkanContext
    {
        // Nullptr on failure
        static std::unique_ptr<VulkanContext> Create();
        ~VulkanContext();

        VulkanContext(const VulkanContext&) = delete;
        VulkanContext& operator=(const VulkanContext&) = delete;

        // Shows up in validation messages and in tools like RenderDoc
        template <typename Handle>
        void SetDebugName(VkObjectType type, Handle handle, const std::string& name) const
        {
            SetObjectName(type, reinterpret_cast<uint64_t>(handle), name);
        }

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

        void SetObjectName(VkObjectType type, uint64_t handle, const std::string& name) const;
    };
}