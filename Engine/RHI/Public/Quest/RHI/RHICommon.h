#pragma once

namespace Quest
{
    // How a texture or vertex attribute stores its data.
    //
    // Unorm: 0 to 1, stored as an integer
    // Snorm: -1 to 1, stored as an integer
    // Srgb:  like Unorm, but the GPU converts to and from linear color
    enum class Format
    {
        Unknown,

        // 8 bits per channel
        R8Unorm,
        R8Snorm,
        R8Uint,
        R8Sint,
        RG8Unorm,
        RG8Snorm,
        RG8Uint,
        RG8Sint,
        RGBA8Unorm,
        RGBA8Snorm,
        RGBA8Uint,
        RGBA8Sint,
        RGBA8Srgb,
        BGRA8Unorm,
        BGRA8Srgb,

        // 16 bits per channel
        R16Unorm,
        R16Snorm,
        R16Uint,
        R16Sint,
        R16Float,
        RG16Unorm,
        RG16Snorm,
        RG16Uint,
        RG16Sint,
        RG16Float,
        RGBA16Unorm,
        RGBA16Snorm,
        RGBA16Uint,
        RGBA16Sint,
        RGBA16Float,

        // 32 bits per channel
        R32Uint,
        R32Sint,
        R32Float,
        RG32Uint,
        RG32Sint,
        RG32Float,
        RGB32Uint, // RGB32 is only for vertex attributes
        RGB32Sint,
        RGB32Float,
        RGBA32Uint,
        RGBA32Sint,
        RGBA32Float,

        // Packed into 32 bits
        RGB10A2Unorm,
        RGB10A2Uint,
        RG11B10Float, // No negative values
        RGB9E5Float,  // No negative values

        // Depth and stencil
        D16Unorm,
        D24UnormS8Uint, // Many AMD GPUs don't support this
        D32Float,
        D32FloatS8Uint,

        // Compressed in blocks of 4x4 pixels
        BC1Unorm, // RGB with 1-bit alpha
        BC1Srgb,
        BC2Unorm, // RGB with 4-bit alpha
        BC2Srgb,
        BC3Unorm, // RGB with smooth alpha
        BC3Srgb,
        BC4Unorm, // R
        BC4Snorm,
        BC5Unorm, // RG
        BC5Snorm,
        BC6HUfloat, // HDR RGB
        BC6HSfloat,
        BC7Unorm, // High quality RGBA
        BC7Srgb,
    };
}