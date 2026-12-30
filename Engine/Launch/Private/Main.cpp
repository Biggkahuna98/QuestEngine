#include <Quest/Core/Log/Log.h>
#include <Quest/Core/Log/LogSink.h>

#include "ApplicationModule.h"

#include <Quest/Platform/Window.h>
#include <Quest/RHI/GraphicsDevice.h>

#include <Quest/Core/Filesystem/File.h>
#include <Quest/Core/Filesystem/Paths.h>

#include <string_view>
#include <chrono>
#include <memory>
#include <thread>

static Quest::LogCategory LogLaunch{"Launch"};

// Read the "--app NAME" from command line
static std::string_view GetAppName(int argc, char** argv)
{
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (std::string_view(argv[i]) == "--app")
            return argv[i + 1];
    }

    return QUEST_DEFAULT_APPLICATION;
}

void LogTest();

int main(int argc, char** argv)
{
    Quest::AddLogSink(Quest::CreateConsoleSink());
    Quest::AddLogSink(Quest::CreateFileSink("Logs/Quest.log"));

    const std::unique_ptr<Quest::Window> window = Quest::Window::Create({.title = "Quest Engine"});
    if (!window)
        return 1;

    const std::unique_ptr<Quest::GraphicsDevice> device = Quest::CreateGraphicsDevice();
    if (!device)
        return 1;

    const std::unique_ptr<Quest::Swapchain> swapchain = device->CreateSwapchain(*window);
    if (!swapchain)
        return 1;

    const auto shaderCode = Quest::ReadBinaryFile(std::string(QUEST_SHADER_CACHE_DIRECTORY) + "/Triangle.spv");
    if (!shaderCode)
        return 1;

    const Quest::Ref<Quest::GraphicsPipeline> pipeline = device->CreateGraphicsPipeline({
        .shaderCode = *shaderCode,
        .colorFormat = swapchain->GetFormat()
    });
    if (!pipeline)
        return 1;

    const Quest::Ref<Quest::CommandList> commandList = device->CreateCommandList();

    ApplicationModule module(GetAppName(argc, argv));
    Quest::Application* app = module.GetApplication();
    if (!app)
    {
        QUEST_ERROR(LogLaunch, "No application to run, exiting program.");
        return 1;
    }

    using Clock = std::chrono::steady_clock;
    Clock::time_point lastTime = Clock::now();
    Quest::WindowSize lastSize = window->GetSize();

    while (!window->ShouldClose())
    {
        window->PollEvents();

        const Quest::WindowSize size = window->GetSize();
        if (size != lastSize)
        {
            QUEST_INFO(LogLaunch, "Window resized to {}x{}", size.width, size.height);
            lastSize = size;
        }

        const Clock::time_point now = Clock::now();
        const float deltaTime = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;

        app->OnUpdate(deltaTime);

        Quest::Texture* backBuffer = swapchain->AcquireNextTexture();
        if (!backBuffer)
        {
            // Nothing limits the frame rate while minimized, so don't use a whole CPU core.
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
        }

        commandList->Begin();
        commandList->BeginRendering(backBuffer, {.r = 0.02f, .g = 0.05f, .b = 0.15f});
        commandList->SetPipeline(pipeline.Get());
        commandList->Draw(3);
        commandList->EndRendering();
        commandList->End();

        device->Submit(commandList.Get());
        swapchain->Present();
    }

    return 0;
}

void LogTest()
{
    QUEST_INFO(LogLaunch, "Hello from {}", "QuestCore.dll");
    QUEST_WARN(LogLaunch, "This is a warning");
    QUEST_ERROR(LogLaunch, "This is error number {}", 1);
    QUEST_TRACE(LogLaunch, "Hidden, because the category starts at Info");
}