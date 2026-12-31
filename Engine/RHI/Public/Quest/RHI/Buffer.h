#pragma once

#include <Quest/Core/Memory/Ref.h>
#include <Quest/Core/EnumFlags.h>
#include <Quest/RHI/RHICommon.h>

#include <cstdint>
#include <string>

namespace Quest
{
    enum class BufferUsage : uint32_t
    {
        Vertex = Bit(0),
        Index = Bit(1),
        Uniform = Bit(2), // Constant buffer
        Storage = Bit(3)  // Structured buffer
    };
    QUEST_ENUM_FLAGS_ENABLE(BufferUsage);

    struct BufferDesc
    {
        std::string debugName;
        uint64_t size = 0; // In bytes
        BufferUsage usage{};
    };

    class Buffer : public RefCounted
    {
    public:
        virtual const BufferDesc& GetDesc() const = 0;
    };
}