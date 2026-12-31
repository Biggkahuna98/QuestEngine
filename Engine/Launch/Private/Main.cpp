#include <Quest/Core/Log/Log.h>
#include <Quest/Core/Log/LogSink.h>

#include <Quest/Engine/Engine.h>
#include "ApplicationModule.h"

#include <Quest/Core/Filesystem/File.h>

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

    const std::unique_ptr<Quest::Engine> engine = Quest::Engine::Create();
    if (!engine)
        return 1;

    const ApplicationModule module(GetAppName(argc, argv));
    Quest::Application* app = module.GetApplication();
    if (!app)
    {
        QUEST_ERROR(LogLaunch, "No application to run, exiting the program.");
        return 1;
    }

    // Run the main ticking loop
    while (engine->Tick(*app))
    {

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