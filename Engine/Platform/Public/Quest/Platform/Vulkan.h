#pragma once

#include <Quest/Platform/Export.h>

#include <cstdint>
#include <span>

// Duplicating the defs from vulkan.h
typedef struct VkInstance_T* VkInstance;
typedef struct VkPhysicalDevice_T* VkPhysicalDevice;
typedef struct VkSurfaceKHR_T* VkSurfaceKHR;

namespace Quest
{
    class Window;

    QUEST_PLATFORM_EXPORT std::span<const char* const> GetVulkanInstanceExtensions();
    QUEST_PLATFORM_EXPORT bool SupportsVulkanPresentation(VkInstance instance, VkPhysicalDevice physicalDevice, uint32_t queueFamily);
    QUEST_PLATFORM_EXPORT VkSurfaceKHR CreateVulkanSurface(const Window& window, VkInstance instance);
}