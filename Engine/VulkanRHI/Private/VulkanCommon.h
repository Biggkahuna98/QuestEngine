#pragma once

#include <Quest/Core/Log/Log.h>

#include <volk.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vk_enum_string_helper.h>

#include <cstdint>
#include <vector>

namespace Quest
{
    inline LogCategory LogVulkan{"Vulkan"};

    // Oldest supported vulkan version
    inline constexpr uint32_t VulkanAPIVersion = VK_API_VERSION_1_3;

    // True if the vulkan call succeeded, log the error if it failed
    inline bool CheckVulkan(VkResult result, const char* call)
    {
        if (result == VK_SUCCESS)
            return true;

        QUEST_ERROR(LogVulkan, "{} returned {}", call, string_VkResult(result));
        return false;
    }

    // Helper for functions that are called once for a count and again for the items
    // Empty vector on failure
    template <typename T, typename Function, typename... Args>
    std::vector<T> EnumerateVulkan(Function function, Args... args)
    {
        uint32_t count = 0;
        function(args..., &count, nullptr);

        std::vector<T> items(count);
        function(args..., &count, items.data());
        items.resize(count);
        return items;
    }
}

#define QUEST_VK_CHECK(call) ::Quest::CheckVulkan((call), #call)