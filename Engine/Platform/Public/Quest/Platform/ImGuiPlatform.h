#pragma once

#include <Quest/Platform/Export.h>

namespace Quest
{
    class Window;

    // Create the ImGui context first
    QUEST_PLATFORM_EXPORT bool InitImGuiPlatform(const Window& window);
    QUEST_PLATFORM_EXPORT void ShutdownImGuiPlatform();

    // Call before ImGui::NewFrame
    QUEST_PLATFORM_EXPORT void BeginImGuiPlatformFrame();
}