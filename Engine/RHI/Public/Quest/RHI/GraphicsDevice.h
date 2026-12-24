#pragma once

#include <Quest/RHI/Export.h>

namespace Quest
{
    class Window;

    class GraphicsDevice
    {
    public:
        virtual ~GraphicsDevice() = default;
    };

    // Returns nullptr on failure
    QUEST_RHI_EXPORT GraphicsDevice* CreateGraphicsDevice(Window& window);
}