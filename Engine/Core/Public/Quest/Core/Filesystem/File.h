#pragma once

#include <Quest/Core/Export.h>

#include <cstddef>
#include <filesystem>
#include <optional>
#include <vector>

namespace Quest
{
    // Returns std::nullopt on failure
    QUEST_CORE_EXPORT std::optional<std::vector<std::byte>> ReadBinaryFile(const std::filesystem::path& path);
}