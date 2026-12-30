#pragma once

#include <Quest/Core/Memory/Ref.h>

#include <cstdint>

namespace Quest
{
    struct TextureDesc
    {
        uint32_t width = 0;
        uint32_t height = 0;
    };

    // What the GPU is about to use a texture for
    enum class TextureState
    {
        Undefined, // The old contents don't matter
        RenderTarget,
        Present,
    };

    class Texture : public RefCounted
    {
    public:
        virtual const TextureDesc& GetDesc() const = 0;
    };
}