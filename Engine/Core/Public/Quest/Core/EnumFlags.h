#pragma once

#include <utility>

// Lets an enum's values be combined with | and checked with HasFlag.
// Put this right after the enum, in the same namespace.
// Won't work for enum's defined inside a class
#define QUEST_ENUM_FLAGS_ENABLE(EnumType)                                            \
    constexpr EnumType operator|(EnumType a, EnumType b)                             \
    {                                                                                \
        return static_cast<EnumType>(std::to_underlying(a) | std::to_underlying(b)); \
    }                                                                                \
    constexpr bool HasFlag(EnumType value, EnumType flag)                            \
    {                                                                                \
        return (std::to_underlying(value) & std::to_underlying(flag)) != 0;          \
    }                                                                                \
    static_assert(true)

namespace Quest
{
    // Bit shift convenience function (use as Bit(2) to get the second spot)
    constexpr uint32_t Bit(const uint32_t index) { return 1u << index; }
}