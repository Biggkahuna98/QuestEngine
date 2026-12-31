#include <Quest/Engine/Engine.h>

#include <Quest/Core/Filesystem/File.h>
#include <Quest/Core/Log/Log.h>
#include <Quest/Engine/Application.h>
#include "ImGuiLayer.h"

#include <thread>

namespace Quest
{
    static LogCategory LogEngine{"Engine"};

    namespace
    {
        struct QuadVertex
        {
            float position[2];
            float uv[2];
        };

        // Matches Instance in Quads.slang
        struct QuadInstance
        {
            float offset[2];
            float scale;
        };

        constexpr uint32_t QuadCount = 3;
        constexpr uint32_t PatternSize = 256;
    }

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

        engine->m_ImGui = ImGuiLayer::Create(*engine->m_Window, *engine->m_Device, engine->m_Swapchain->GetFormat());
        if (!engine->m_ImGui)
            return nullptr;

        if (!engine->CreateScene())
            return nullptr;

        return engine;
    }

    Engine::Engine() = default;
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
        m_Time += deltaTime;

        m_ImGui->BeginFrame();
        app.OnUpdate(deltaTime);
        m_ImGui->EndFrame();
        Render();

        return true;
    }

    bool Engine::CreateScene()
    {
        const auto quadShader = ReadBinaryFile(QUEST_SHADER_CACHE_DIRECTORY "/Quads.spv");
        const auto patternShader = ReadBinaryFile(QUEST_SHADER_CACHE_DIRECTORY "/Pattern.spv");
        if (!quadShader || !patternShader)
            return false;

        m_QuadPipeline = m_Device->CreateGraphicsPipeline({
            .debugName = "Quads",
            .shaderCode = *quadShader,
            .bindings = {BindingType::StructuredBuffer, BindingType::Texture, BindingType::Texture,
                         BindingType::Sampler},
            .vertexBuffers = {{.stride = sizeof(QuadVertex)}},
            .vertexAttributes = {
                {.format = Format::RG32Float, .offset = offsetof(QuadVertex, position)},
                {.format = Format::RG32Float, .offset = offsetof(QuadVertex, uv)},
            },
            .colorFormats = {m_Swapchain->GetFormat()},
        });
        m_PatternPipeline = m_Device->CreateComputePipeline({
            .debugName = "Pattern",
            .shaderCode = *patternShader,
            .bindings = {BindingType::RWTexture},
        });

        constexpr QuadVertex vertices[] = {
            {{-0.5f, -0.5f}, {0.0f, 1.0f}},
            {{0.5f, -0.5f}, {1.0f, 1.0f}},
            {{0.5f, 0.5f}, {1.0f, 0.0f}},
            {{-0.5f, 0.5f}, {0.0f, 0.0f}},
        };
        constexpr uint16_t indices[] = {0, 1, 2, 2, 3, 0};
        constexpr QuadInstance instances[QuadCount] = {
            {{-0.9f, 0.0f}, 0.5f},
            {{0.0f, 0.0f}, 1.0f},
            {{0.9f, 0.0f}, 0.5f},
        };
        m_QuadVertices = m_Device->CreateBuffer(
            {.debugName = "Quad Vertices", .size = sizeof(vertices), .usage = BufferUsage::Vertex},
            std::as_bytes(std::span(vertices)));
        m_QuadIndices = m_Device->CreateBuffer(
            {.debugName = "Quad Indices", .size = sizeof(indices), .usage = BufferUsage::Index},
            std::as_bytes(std::span(indices)));
        m_QuadInstances = m_Device->CreateBuffer(
            {.debugName = "Quad Instances", .size = sizeof(instances), .usage = BufferUsage::Storage},
            std::as_bytes(std::span(instances)));

        constexpr uint32_t checkerPixels[] = {0xFFFFFFFF, 0xFF404040, 0xFF404040, 0xFFFFFFFF};
        m_Checker = m_Device->CreateTexture(
            {.debugName = "Checker", .width = 2, .height = 2, .format = Format::RGBA8Srgb},
            std::as_bytes(std::span(checkerPixels)));
        m_Pattern = m_Device->CreateTexture({
            .debugName = "Pattern",
            .width = PatternSize,
            .height = PatternSize,
            .format = Format::RGBA8Unorm,
            .usage = TextureUsage::Sampled | TextureUsage::Storage,
        });
        m_Sampler = m_Device->CreateSampler({.debugName = "Linear Repeat"});

        return m_QuadPipeline && m_PatternPipeline && m_QuadVertices && m_QuadIndices && m_QuadInstances &&
               m_Checker && m_Pattern && m_Sampler;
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

        m_CommandList->Dispatch({
            .pipeline = m_PatternPipeline.Get(),
            .bindings = {m_Pattern.Get()},
            .constants = m_Time,
            .groupCountX = PatternSize / 8,
            .groupCountY = PatternSize / 8,
        });

        const TextureDesc& target = backBuffer->GetDesc();
        m_CommandList->BeginRendering({
            .colorTargets = {{.texture = backBuffer, .clearColor = {.r = 0.02f, .g = 0.05f, .b = 0.15f}}},
        });
        m_CommandList->Draw({
            .pipeline = m_QuadPipeline.Get(),
            .vertexBuffers = {m_QuadVertices.Get()},
            .bindings = {m_QuadInstances.Get(), m_Pattern.Get(), m_Checker.Get(), m_Sampler.Get()},
            .constants = static_cast<float>(target.width) / static_cast<float>(target.height),
            .indexBuffer = m_QuadIndices.Get(),
            .indexFormat = IndexFormat::Uint16,
            .count = 6,
            .instanceCount = QuadCount,
        });
        m_CommandList->EndRendering();
        m_ImGui->Render(*m_CommandList, backBuffer);
        m_CommandList->End();

        m_Device->Submit(m_CommandList.Get());
        m_Swapchain->Present();
    }
}