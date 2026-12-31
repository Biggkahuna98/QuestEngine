#include <Quest/Platform/ImGuiPlatform.h>
#include <Quest/Platform/Window.h>

#include <backends/imgui_impl_sdl3.h>

namespace Quest
{
    bool InitImGuiPlatform(const Window& window)
    {
        return ImGui_ImplSDL3_InitForOther(static_cast<SDL_Window*>(window.GetHandle()));
    }

    void ShutdownImGuiPlatform()
    {
        ImGui_ImplSDL3_Shutdown();
    }

    void BeginImGuiPlatformFrame()
    {
        ImGui_ImplSDL3_NewFrame();
    }
}