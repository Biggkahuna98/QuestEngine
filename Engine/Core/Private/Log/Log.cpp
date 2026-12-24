#include <Quest/Core/Log/Log.h>
#include <Quest/Core/Log/LogSink.h>

#include <vector>
#include <mutex>

namespace Quest
{
    namespace
    {
        struct Logger
        {
            std::mutex mutex;
            std::vector<std::unique_ptr<ILogSink>> sinks;
        };

        Logger& GetLogger()
        {
            static Logger logger;
            return logger;
        }

        std::string_view ToString(LogLevel level)
        {
            switch (level)
            {
            case LogLevel::Trace:   return "trace";
            case LogLevel::Info:    return "info";
            case LogLevel::Warning: return "warning";
            case LogLevel::Error:   return "error";
            }
            return "unknown";
        }
    }

    void AddLogSink(std::unique_ptr<ILogSink> sink)
    {
        if (!sink)
            return;

        Logger& logger = GetLogger();
        std::scoped_lock lock(logger.mutex);
        logger.sinks.push_back(std::move(sink));
    }

    void WriteLog(const LogCategory& category, LogLevel level, std::string_view message)
    {
        const LogRecord record{std::chrono::system_clock::now(), level, category.GetName(), message};

        Logger& logger = GetLogger();
        std::scoped_lock lock(logger.mutex);
        for (const auto& sink : logger.sinks)
        {
            sink->Write(record);

            // Save errors right away, in case the program is about to crash.
            if (level >= LogLevel::Error)
                sink->Flush();
        }
    }

    std::string FormatLogRecord(const LogRecord& record, std::string_view levelColor)
    {
        static const std::chrono::time_zone* const zone = std::chrono::current_zone();
        const auto time = zone->to_local(std::chrono::floor<std::chrono::milliseconds>(record.time));
        const std::string_view reset = levelColor.empty() ? "" : "\x1b[0m";

        return std::format("[{:%Y-%m-%d %H:%M:%S}] [{}] [{}{}{}] {}\n",
            time, record.category, levelColor, ToString(record.level), reset, record.message);
    }
}