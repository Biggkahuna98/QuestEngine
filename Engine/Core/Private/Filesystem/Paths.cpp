#include <Quest/Core/Filesystem/Paths.h>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #define NOMINMAX
    #include <Windows.h>

    #include <string>
#endif

namespace Quest
{
    std::filesystem::path GetExecutableDirectory()
    {
        #if defined(_WIN32)
            std::wstring path(MAX_PATH, L'\0');
            DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));

            // If length didn't fit, try with more room
            while (length == path.size())
            {
                path.resize(path.size() * 2);
                length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
            }

            path.resize(length);

            return std::filesystem::path(path).parent_path();
        #elif defined(__linux__)
            return std::filesystem::read_symlink("/proc/self/exe").parent_path();
        #else
            #error "GetExecutableDirectory is not implemented for this platform"
        #endif
    }
}