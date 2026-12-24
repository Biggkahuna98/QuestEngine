#pragma once

#include <Quest/Core/Export.h>

#include <filesystem>

namespace Quest
{
    // The directory the .exe is in
    QUEST_CORE_EXPORT std::filesystem::path GetExecutableDirectory();
}