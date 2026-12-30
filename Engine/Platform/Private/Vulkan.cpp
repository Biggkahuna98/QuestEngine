#include <Quest/Platform/Vulkan.h>
#include <Quest/Platform/Window.h>

#include "PlatformLog.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_vulkan.h>

namespace Quest
{
    std::span<const char* const> GetVulkanInstanceExtensions()
    {
        uint32_t count = 0;
        const char* const* extensions = SDL_Vulkan_GetInstanceExtensions(&count);
        if (!extensions)
        {
            QUEST_ERROR(LogPlatform, "Could not get the Vulkan instance extensions: {}", SDL_GetError());
            return {};
        }

        return {extensions, count};
    }

    bool SupportsVulkanPresentation(VkInstance instance, VkPhysicalDevice physicalDevice, uint32_t queueFamily)
    {
        return SDL_Vulkan_GetPresentationSupport(instance, physicalDevice, queueFamily);
    }

    VkSurfaceKHR CreateVulkanSurface(const Window& window, VkInstance instance)
    {
        VkSurfaceKHR surface = nullptr;
        if (!SDL_Vulkan_CreateSurface(static_cast<SDL_Window*>(window.GetHandle()), instance, nullptr, &surface))
        {
            QUEST_ERROR(LogPlatform, "Could not create Vulkan surface: {}", SDL_GetError());
            return nullptr;
        }

        return surface;
    }
}
