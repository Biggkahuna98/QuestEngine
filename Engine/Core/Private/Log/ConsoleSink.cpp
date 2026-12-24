#include <Quest/Core/Log/LogSink.h>

#include <cstdio>
#include <print>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #define NOMINMAX
    #include <Windows.h>
#else
    #include <unistd.h>
#endif

namespace Quest
{
    namespace
    {
        // Returns false if the output goes to a file or a pipe or where color codes show as junk
        bool EnableConsoleColor()
        {
            #ifdef _WIN32
                const HANDLE console = GetStdHandle(STD_OUTPUT_HANDLE);
                DWORD mode = 0;
                return GetConsoleMode(console, &mode) && SetConsoleMode(console, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
            #else
                return isatty(STDOUT_FILENO) != 0;
            #endif
        }

        std::string_view GetColor(LogLevel level)
        {
            switch (level)
            {
            case LogLevel::Trace:   return "\x1b[90m"; // gray
            case LogLevel::Info:    return "\x1b[32m"; // green
            case LogLevel::Warning: return "\x1b[33m"; // yellow
            case LogLevel::Error:   return "\x1b[31m"; // red
            }
            return {};
        }

        class ConsoleSink final : public ILogSink
        {
        public:
            void Write(const LogRecord& record) override
            {
                const std::string line = FormatLogRecord(record, m_UseColor ? GetColor(record.level) : "");
                std::print(stdout, "{}", line);
            }

            void Flush() override
            {
                std::fflush(stdout);
            }

        private:
            bool m_UseColor = EnableConsoleColor();
        };
    }

    std::unique_ptr<ILogSink> CreateConsoleSink()
    {
        return std::make_unique<ConsoleSink>();
    }
}