#include <Quest/Core/Assert.h>

#include "CoreLog.h"

#include <exception>

namespace Quest
{
    void AssertFailed(const char* expression, const char* file, int line)
    {
        QUEST_ERROR(LogCore, "Assertion failed: {} at {}:{}", expression, file, line);
        std::terminate();
    }
}