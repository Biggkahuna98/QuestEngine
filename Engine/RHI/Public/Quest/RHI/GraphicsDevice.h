#pragma once

#include <Quest/RHI/Export.h>

#include <memory>

namespace Quest
{
    class GraphicsDevice
    {
    public:
        virtual ~GraphicsDevice() = default;
    };

    // Create a Window first. Returns nullptr on failure.
    QUEST_RHI_EXPORT std::unique_ptr<GraphicsDevice> CreateGraphicsDevice();
}