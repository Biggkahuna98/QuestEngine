#pragma once

#include <Quest/Core/Export.h>

namespace Quest
{
    // Logs the failed assertion, then ends the program
    [[noreturn]] QUEST_CORE_EXPORT void AssertFailed(const char* expression, const char* file, int line);
}

#define QUEST_ASSERT(expr)                                             \
    do                                                              \
    {                                                               \
        if (!(expr))                                                \
            ::Quest::AssertFailed(#expr, __FILE__, __LINE__);       \
    } while (false)