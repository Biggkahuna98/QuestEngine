#pragma once

#include <Quest/Engine/Export.h>
#include <Quest/Platform/Window.h>
#include <Quest/RHI/GraphicsDevice.h>

#include <chrono>
#include <memory>
#include <optional>

namespace Quest
{
    class Application;

    // Owns the window and everything needed to draw to it
    class QUEST_ENGINE_EXPORT Engine
    {
    public:
        // Returns nullptr on failure
        static std::unique_ptr<Engine> Create();
        ~Engine();

        Engine(const Engine&) = delete;
        Engine& operator=(const Engine&) = delete;

        // Runs one frame. Returns false once the user closes the window.
        bool Tick(Application& app);

    private:
        using Clock = std::chrono::steady_clock;

        Engine() = default;

        bool CreatePipeline();
        void Render();

        // Destroyed in reverse order, so the device outlives everything it created
        std::unique_ptr<Window> m_Window;
        std::unique_ptr<GraphicsDevice> m_Device;
        std::unique_ptr<Swapchain> m_Swapchain;
        Ref<CommandList> m_CommandList;
        Ref<GraphicsPipeline> m_Pipeline; // Moves to a renderer later

        WindowSize m_WindowSize;
        std::optional<Clock::time_point> m_LastTime; // Empty until the first frame
    };
}