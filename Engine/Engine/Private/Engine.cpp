#include <Quest/Engine/Engine.h>

#include <Quest/Core/Filesystem/File.h>
#include <Quest/Core/Log/Log.h>
#include <Quest/Engine/Application.h>

#include <thread>

namespace Quest
{
    static LogCategory LogEngine{"Engine"};

    std::unique_ptr<Engine> Engine::Create()
    {
        std::unique_ptr<Engine> engine(new Engine());

        engine->m_Window = Window::Create({.title = "Quest Engine"});
        if (!engine->m_Window)
            return nullptr;
        engine->m_WindowSize = engine->m_Window->GetSize();

        engine->m_Device = CreateGraphicsDevice();
        if (!engine->m_Device)
            return nullptr;

        engine->m_Swapchain = engine->m_Device->CreateSwapchain(*engine->m_Window);
        if (!engine->m_Swapchain)
            return nullptr;

        engine->m_CommandList = engine->m_Device->CreateCommandList();

        if (!engine->CreatePipeline())
            return nullptr;

        return engine;
    }

    Engine::~Engine() = default;

    bool Engine::Tick(Application& app)
    {
        m_Window->PollEvents();
        if (m_Window->ShouldClose())
            return false;

        const WindowSize size = m_Window->GetSize();
        if (size != m_WindowSize)
        {
            QUEST_INFO(LogEngine, "Window resized to {}x{}", size.width, size.height);
            m_WindowSize = size;
        }

        const Clock::time_point now = Clock::now();
        const float deltaTime = m_LastTime ? std::chrono::duration<float>(now - *m_LastTime).count() : 0.0f;
        m_LastTime = now;

        app.OnUpdate(deltaTime);
        Render();

        return true;
    }

    bool Engine::CreatePipeline()
    {
        const auto shaderCode = ReadBinaryFile(QUEST_SHADER_CACHE_DIRECTORY "/Triangle.spv");
        if (!shaderCode)
            return false;

        m_Pipeline = m_Device->CreateGraphicsPipeline({
            .shaderCode = *shaderCode,
            .colorFormat = m_Swapchain->GetFormat(),
        });
        return static_cast<bool>(m_Pipeline);
    }

    void Engine::Render()
    {
        Texture* backBuffer = m_Swapchain->AcquireNextTexture();
        if (!backBuffer)
        {
            // Nothing limits the frame rate while minimized, so don't use a whole CPU core.
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            return;
        }

        m_CommandList->Begin();
        m_CommandList->BeginRendering(backBuffer, {.r = 0.02f, .g = 0.05f, .b = 0.15f});
        m_CommandList->SetPipeline(m_Pipeline.Get());
        m_CommandList->Draw(3);
        m_CommandList->EndRendering();
        m_CommandList->End();

        m_Device->Submit(m_CommandList.Get());
        m_Swapchain->Present();
    }
}