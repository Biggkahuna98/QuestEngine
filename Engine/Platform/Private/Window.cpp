#include <Quest/Platform/Window.h>

#include "PlatformLog.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_events.h>

#include <backends/imgui_impl_sdl3.h>

namespace Quest
{
    std::unique_ptr<Window> Window::Create(const WindowCreateInfo& info)
    {
        if (!SDL_InitSubSystem(SDL_INIT_VIDEO))
        {
            QUEST_ERROR(LogPlatform, "Could not start SDL: {}", SDL_GetError());
            return nullptr;
        }

        constexpr SDL_WindowFlags flags = SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;

        SDL_Window* handle = SDL_CreateWindow(info.title.c_str(), info.width, info.height, flags);
        if (!handle)
        {
            QUEST_ERROR(LogPlatform, "Could not create a window: {}", SDL_GetError());
            SDL_QuitSubSystem(SDL_INIT_VIDEO);
            return nullptr;
        }

        QUEST_INFO(LogPlatform, "Created window \"{}\" ({}x{})", info.title, info.width, info.height);

        return std::unique_ptr<Window>(new Window(handle));
    }

    void Window::PollEvents()
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (ImGui::GetCurrentContext())
                ImGui_ImplSDL3_ProcessEvent(&event);

            if (event.type == SDL_EVENT_QUIT)
                m_ShouldClose = true;

            if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)
                m_ShouldClose = true;
        }
    }

    WindowSize Window::GetSize() const
    {
        WindowSize size;
        SDL_GetWindowSizeInPixels(static_cast<SDL_Window*>(m_Handle), &size.width, &size.height);
        return size;
    }

    Window::~Window()
    {
        SDL_DestroyWindow(static_cast<SDL_Window*>(m_Handle));
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }
}