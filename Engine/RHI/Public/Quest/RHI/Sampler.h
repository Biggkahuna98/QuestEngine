#pragma once

#include <Quest/Core/Memory/Ref.h>

#include <string>

namespace Quest
{
    enum class Filter
    {
        Nearest,
        Linear
    };

    // What happens outside the 0 to 1 range of texture coordinates
    enum class AddressMode
    {
        Repeat,
        ClampToEdge
    };

    struct SamplerDesc
    {
        std::string debugName;
        Filter filter = Filter::Linear;
        AddressMode addressMode = AddressMode::Repeat;
    };

    // How a shader reads a texture. One sampler can be used with many textures.
    class Sampler : public RefCounted
    {
    };
}