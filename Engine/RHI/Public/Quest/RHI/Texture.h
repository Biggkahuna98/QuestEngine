#pragma once

#include <Quest/Core/Memory/Ref.h>
#include <Quest/Core/EnumFlags.h>
#include <Quest/RHI/RHICommon.h>

#include <cstdint>
#include <string>

namespace Quest
{
    // Everything a texture will be used for. Combine them with |.
    enum class TextureUsage : uint32_t
    {
        Sampled = Bit(0), // Texture2D
        Storage = Bit(1), // RWTexture2D
        RenderTarget = Bit(2),
        DepthTarget = Bit(3)
    };
    QUEST_ENUM_FLAGS_ENABLE(TextureUsage);

    struct TextureDesc
    {
        std::string debugName;
        uint32_t width = 0;
        uint32_t height = 0;
        uint32_t mipLevels = 1; // Only sampled textures can have more than one
        Format format = Format::Unknown;
        TextureUsage usage = TextureUsage::Sampled;
    };

    // What the GPU is about to use a texture for
    enum class TextureState
    {
        Undefined, // The old contents don't matter
        RenderTarget,
        DepthTarget,
        ShaderRead,
        ShaderWrite, // Only compute shaders write to textures
        CopyDestination,
        Present,
    };

    class Texture : public RefCounted
    {
    public:
        virtual const TextureDesc& GetDesc() const = 0;
    };
}