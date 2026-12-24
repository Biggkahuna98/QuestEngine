#pragma once

#include <Quest/Core/Export.h>


#include <format>
#include <string_view>

namespace Quest
{
    // Least to most serious
    enum class LogLevel { Trace, Info, Warning, Error };

    class LogCategory
    {
    public:
        constexpr explicit LogCategory(std::string_view name, LogLevel minLevel = LogLevel::Info)
            : m_Name(name), m_MinLevel(minLevel)
        {}

        std::string_view GetName() { return m_Name; }
        std::string_view GetName() const { return m_Name; }
        LogLevel GetMinLevel() { return m_MinLevel; }

        bool IsEnabled(LogLevel level) { return level >= m_MinLevel; }
        void SetMinLevel(LogLevel level) { m_MinLevel = level; }

    private:
        std::string_view m_Name;
        LogLevel m_MinLevel;
    };

    // Send a message to every sink
    QUEST_CORE_EXPORT void WriteLog(const LogCategory& category, LogLevel level, std::string_view message);

    template <typename... Args>
    void Log(const LogCategory& category, LogLevel level, std::format_string<Args...> format, Args&&... args)
    {
        WriteLog(category, level, std::format(format, std::forward<Args>(args)...));
    }
}

#define QUEST_LOG(category, level, ...)                     \
    do                                                      \
    {                                                       \
        if ((category).IsEnabled(level))                    \
            ::Quest::Log((category), (level), __VA_ARGS__);   \
    } while (false)

#define QUEST_TRACE(category, ...) QUEST_LOG(category, ::Quest::LogLevel::Trace, __VA_ARGS__)
#define QUEST_INFO(category, ...)  QUEST_LOG(category, ::Quest::LogLevel::Info, __VA_ARGS__)
#define QUEST_WARN(category, ...)  QUEST_LOG(category, ::Quest::LogLevel::Warning, __VA_ARGS__)
#define QUEST_ERROR(category, ...) QUEST_LOG(category, ::Quest::LogLevel::Error, __VA_ARGS__)