#pragma once

#include <Quest/Core/Containers/StaticVector.h>
#include <Quest/RHI/Buffer.h>
#include <Quest/RHI/Sampler.h>
#include <Quest/RHI/Texture.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <variant>

namespace Quest
{
    inline constexpr uint32_t MaxBindings = 16;
    inline constexpr uint32_t MaxPushConstantSize = 128; // Every GPU supports this much

    // The type of a global shader parameter, named after the types in Slang
    enum class BindingType
    {
        None, // Skips a binding number that the shader doesn't use
        ConstantBuffer,
        StructuredBuffer,
        RWStructuredBuffer, // Compute only
        Texture,
        RWTexture, // Compute only
        Sampler,
    };
    using BindingTypes = StaticVector<BindingType, MaxBindings>;

    // What to put in one of a pipeline's bindings
    using ResourceBinding = std::variant<std::monostate, Buffer*, Texture*, Sampler*>;
    using ResourceBindings = StaticVector<ResourceBinding, MaxBindings>;

    // A small struct to pass straight to the shader, without a buffer
    struct PushConstants
    {
        PushConstants() = default;

        template <typename T>
            requires std::is_trivially_copyable_v<T>
        PushConstants(const T& value)
            : size(sizeof(T))
        {
            static_assert(sizeof(T) <= MaxPushConstantSize && sizeof(T) % 4 == 0);
            std::memcpy(data, &value, sizeof(T));
        }

        std::byte data[MaxPushConstantSize];
        uint32_t size = 0;
    };
}