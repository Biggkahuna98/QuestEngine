#pragma once

#include <utility>

namespace Quest
{
    template <typename T>
    inline constexpr bool IsFlags = false;

    template <typename T>
        requires IsFlags<T>
    constexpr T operator|(T a, T b)
    {
        return static_cast<T>(std::to_underlying(a) | std::to_underlying(b));
    }

    template <typename T>
        requires IsFlags<T>
    constexpr bool HasFlag(T value, T flag)
    {
        return (std::to_underlying(value) & std::to_underlying(flag)) != 0;
    }
}