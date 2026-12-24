#pragma once

#include <Quest/Core/Export.h>

#include <filesystem>
#include <string_view>
#include <windows.h>

namespace Quest
{
#ifdef _WIN32
    inline constexpr std::string_view DynamicLibraryExtension = ".dll";
#else
    inline constexpr std::string_view DynamicLibraryExtension = ".so";
#endif

    // Loads a DLL and unloads when destroyed
    class QUEST_CORE_EXPORT DynamicLibrary
    {
    public:
        DynamicLibrary() = default;
        explicit DynamicLibrary(const std::filesystem::path& path);
        ~DynamicLibrary();

        DynamicLibrary(DynamicLibrary&& other) noexcept;
        DynamicLibrary& operator=(DynamicLibrary&& other) noexcept;

        bool IsLoaded() const { return m_Handle != nullptr; }

        // Returns nullptr if the DLL doesn't export a function with this name
        template <typename Function>
        Function* GetFunction(const char* name) const
        {
            return reinterpret_cast<Function*>(GetSymbol(name));
        }

    private:
        void* GetSymbol(const char* name) const;

        void* m_Handle = nullptr;
    };
}
