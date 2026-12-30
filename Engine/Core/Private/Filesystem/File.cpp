#include <Quest/Core/Filesystem/File.h>

#include "CoreLog.h"

#include <fstream>
#include <system_error>

namespace Quest
{
    std::optional<std::vector<std::byte>> ReadBinaryFile(const std::filesystem::path& path)
    {
        std::error_code error;
        const std::uintmax_t size = std::filesystem::file_size(path, error);
        if (error)
        {
            QUEST_ERROR(LogCore, "Can't open {}: {}", path.string(), error.message());
            return std::nullopt;
        }

        std::vector<std::byte> bytes(size);
        std::ifstream file(path, std::ios::binary);
        if (!file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size)))
        {
            QUEST_ERROR(LogCore, "Can't read {}", path.string());
            return std::nullopt;
        }

        return bytes;
    }
}