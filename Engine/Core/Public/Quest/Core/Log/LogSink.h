#pragma once

#include <Quest/Core/Export.h>
#include "Log.h"

#include <chrono>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>


namespace Quest
{
    // Only exists during the ILogSink::Write
    struct LogRecord
    {
        std::chrono::system_clock::time_point time;
        LogLevel level;
        std::string_view category;
        std::string_view message;
    };

    class ILogSink
    {
    public:
        virtual ~ILogSink() = default;
        virtual void Write(const LogRecord& record) = 0;
        virtual void Flush() = 0;
    };

    QUEST_CORE_EXPORT void AddLogSink(std::unique_ptr<ILogSink> sink);
    QUEST_CORE_EXPORT std::unique_ptr<ILogSink> CreateConsoleSink();

    // Return nullptr if file can't be opened
    QUEST_CORE_EXPORT std::unique_ptr<ILogSink> CreateFileSink(const std::filesystem::path& path);

    // levelColor is an optional ANSI color code
    QUEST_CORE_EXPORT std::string FormatLogRecord(const LogRecord& record, std::string_view levelColor = {});
}
