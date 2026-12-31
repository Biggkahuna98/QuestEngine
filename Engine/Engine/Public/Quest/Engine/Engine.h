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
    class ImGuiLayer;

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

        Engine();

        bool CreateScene();
        void Render();

        // Destroyed in reverse order, so the device outlives everything it created
        std::unique_ptr<Window> m_Window;
        std::unique_ptr<GraphicsDevice> m_Device;
        std::unique_ptr<Swapchain> m_Swapchain;
        Ref<CommandList> m_CommandList;
        std::unique_ptr<ImGuiLayer> m_ImGui;

        // Moves to a renderer later
        Ref<GraphicsPipeline> m_QuadPipeline;
        Ref<ComputePipeline> m_PatternPipeline;
        Ref<Buffer> m_QuadVertices;
        Ref<Buffer> m_QuadIndices;
        Ref<Buffer> m_QuadInstances;
        Ref<Texture> m_Checker;
        Ref<Texture> m_Pattern;
        Ref<Sampler> m_Sampler;

        WindowSize m_WindowSize;
        std::optional<Clock::time_point> m_LastTime; // Empty until the first frame
        float m_Time = 0.0f; // Seconds since the first frame
    };
}