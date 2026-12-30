#pragma once

#include <Quest/Core/Log/Log.h>
#include <Quest/RHI/RHICommon.h>

#include <volk.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vk_enum_string_helper.h>

#include <cstdint>
#include <vector>

namespace Quest
{
    inline LogCategory LogVulkan{"Vulkan"};

    // Oldest supported vulkan version
    inline constexpr uint32_t VulkanAPIVersion = VK_API_VERSION_1_4;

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

    // Vulkan format converions
    inline VkFormat FormatToVulkan(Format format)
    {
        switch (format)
        {
            case Format::Unknown: return VK_FORMAT_UNDEFINED;

            // 8 bits per channel
            case Format::R8Unorm: return VK_FORMAT_R8_UNORM;
            case Format::R8Snorm: return VK_FORMAT_R8_SNORM;
            case Format::R8Uint: return VK_FORMAT_R8_UINT;
            case Format::R8Sint: return VK_FORMAT_R8_SINT;
            case Format::RG8Unorm: return VK_FORMAT_R8G8_UNORM;
            case Format::RG8Snorm: return VK_FORMAT_R8G8_SNORM;
            case Format::RG8Uint: return VK_FORMAT_R8G8_UINT;
            case Format::RG8Sint: return VK_FORMAT_R8G8_SINT;
            case Format::RGBA8Unorm: return VK_FORMAT_R8G8B8A8_UNORM;
            case Format::RGBA8Snorm: return VK_FORMAT_R8G8B8A8_SNORM;
            case Format::RGBA8Uint: return VK_FORMAT_R8G8B8A8_UINT;
            case Format::RGBA8Sint: return VK_FORMAT_R8G8B8A8_SINT;
            case Format::RGBA8Srgb: return VK_FORMAT_R8G8B8A8_SRGB;
            case Format::BGRA8Unorm: return VK_FORMAT_B8G8R8A8_UNORM;
            case Format::BGRA8Srgb: return VK_FORMAT_B8G8R8A8_SRGB;

            // 16 bits per channel
            case Format::R16Unorm: return VK_FORMAT_R16_UNORM;
            case Format::R16Snorm: return VK_FORMAT_R16_SNORM;
            case Format::R16Uint: return VK_FORMAT_R16_UINT;
            case Format::R16Sint: return VK_FORMAT_R16_SINT;
            case Format::R16Float: return VK_FORMAT_R16_SFLOAT;
            case Format::RG16Unorm: return VK_FORMAT_R16G16_UNORM;
            case Format::RG16Snorm: return VK_FORMAT_R16G16_SNORM;
            case Format::RG16Uint: return VK_FORMAT_R16G16_UINT;
            case Format::RG16Sint: return VK_FORMAT_R16G16_SINT;
            case Format::RG16Float: return VK_FORMAT_R16G16_SFLOAT;
            case Format::RGBA16Unorm: return VK_FORMAT_R16G16B16A16_UNORM;
            case Format::RGBA16Snorm: return VK_FORMAT_R16G16B16A16_SNORM;
            case Format::RGBA16Uint: return VK_FORMAT_R16G16B16A16_UINT;
            case Format::RGBA16Sint: return VK_FORMAT_R16G16B16A16_SINT;
            case Format::RGBA16Float: return VK_FORMAT_R16G16B16A16_SFLOAT;

            // 32 bits per channel
            case Format::R32Uint: return VK_FORMAT_R32_UINT;
            case Format::R32Sint: return VK_FORMAT_R32_SINT;
            case Format::R32Float: return VK_FORMAT_R32_SFLOAT;
            case Format::RG32Uint: return VK_FORMAT_R32G32_UINT;
            case Format::RG32Sint: return VK_FORMAT_R32G32_SINT;
            case Format::RG32Float: return VK_FORMAT_R32G32_SFLOAT;
            case Format::RGB32Uint: return VK_FORMAT_R32G32B32_UINT;
            case Format::RGB32Sint: return VK_FORMAT_R32G32B32_SINT;
            case Format::RGB32Float: return VK_FORMAT_R32G32B32_SFLOAT;
            case Format::RGBA32Uint: return VK_FORMAT_R32G32B32A32_UINT;
            case Format::RGBA32Sint: return VK_FORMAT_R32G32B32A32_SINT;
            case Format::RGBA32Float: return VK_FORMAT_R32G32B32A32_SFLOAT;

            // Packed into 32 bits. Vulkan lists these channels from the highest bit down, so the order looks reversed.
            case Format::RGB10A2Unorm: return VK_FORMAT_A2B10G10R10_UNORM_PACK32;
            case Format::RGB10A2Uint: return VK_FORMAT_A2B10G10R10_UINT_PACK32;
            case Format::RG11B10Float: return VK_FORMAT_B10G11R11_UFLOAT_PACK32;
            case Format::RGB9E5Float: return VK_FORMAT_E5B9G9R9_UFLOAT_PACK32;

            // Depth and stencil
            case Format::D16Unorm: return VK_FORMAT_D16_UNORM;
            case Format::D24UnormS8Uint: return VK_FORMAT_D24_UNORM_S8_UINT;
            case Format::D32Float: return VK_FORMAT_D32_SFLOAT;
            case Format::D32FloatS8Uint: return VK_FORMAT_D32_SFLOAT_S8_UINT;

            // Compressed in blocks of 4x4 pixels
            case Format::BC1Unorm: return VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
            case Format::BC1Srgb: return VK_FORMAT_BC1_RGBA_SRGB_BLOCK;
            case Format::BC2Unorm: return VK_FORMAT_BC2_UNORM_BLOCK;
            case Format::BC2Srgb: return VK_FORMAT_BC2_SRGB_BLOCK;
            case Format::BC3Unorm: return VK_FORMAT_BC3_UNORM_BLOCK;
            case Format::BC3Srgb: return VK_FORMAT_BC3_SRGB_BLOCK;
            case Format::BC4Unorm: return VK_FORMAT_BC4_UNORM_BLOCK;
            case Format::BC4Snorm: return VK_FORMAT_BC4_SNORM_BLOCK;
            case Format::BC5Unorm: return VK_FORMAT_BC5_UNORM_BLOCK;
            case Format::BC5Snorm: return VK_FORMAT_BC5_SNORM_BLOCK;
            case Format::BC6HUfloat: return VK_FORMAT_BC6H_UFLOAT_BLOCK;
            case Format::BC6HSfloat: return VK_FORMAT_BC6H_SFLOAT_BLOCK;
            case Format::BC7Unorm: return VK_FORMAT_BC7_UNORM_BLOCK;
            case Format::BC7Srgb: return VK_FORMAT_BC7_SRGB_BLOCK;
        }
        return VK_FORMAT_UNDEFINED;
    }
}

#define QUEST_VK_CHECK(call) ::Quest::CheckVulkan((call), #call)