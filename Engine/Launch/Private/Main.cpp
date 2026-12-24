#include <Quest/Core/Log/Log.h>
#include <Quest/Core/Log/LogSink.h>

static Quest::LogCategory LogLaunch{"Launch"};

int main()
{
    Quest::AddLogSink(Quest::CreateConsoleSink());
    Quest::AddLogSink(Quest::CreateFileSink("Logs/Quest.log"));

    QUEST_INFO(LogLaunch, "Hello from {}", "QuestCore.dll");
    QUEST_WARN(LogLaunch, "This is a warning");
    QUEST_ERROR(LogLaunch, "This is error number {}", 1);
    QUEST_TRACE(LogLaunch, "Hidden, because the category starts at Info");

    return 0;
}