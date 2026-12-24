#include <Quest/Core/Module/DynamicLibrary.h>

#include "../CoreLog.h"

#include <string>
#include <utility>

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #define NOMINMAX
    #include <Windows.h>

    #include <system_error>
#else
    #include <dlfcn.h>
#endif

namespace Quest
{
    namespace
    {
        void* OpenLibrary(const std::filesystem::path& path)
        {
#ifdef _WIN32
            return LoadLibraryW(path.c_str());
#else
            return dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
#endif
        }

        void CloseLibrary(void* handle)
        {
#ifdef _WIN32
            FreeLibrary(static_cast<HMODULE>(handle));
#else
            dlclose(handle);
#endif
        }

        std::string GetLastLibraryError()
        {
#ifdef _WIN32
            return std::system_category().message(static_cast<int>(GetLastError()));
#else
            const char* message = dlerror();
            return message ? message : "unknown error";
#endif
        }
    }

    DynamicLibrary::DynamicLibrary(const std::filesystem::path& path)
        : m_Handle(OpenLibrary(path))
    {
        if (!m_Handle)
        {
            const std::string reason = GetLastLibraryError();
            QUEST_ERROR(LogCore, "Could not load {}: {}", path.string(), reason);
        }
    }

    DynamicLibrary::~DynamicLibrary()
    {
        if (m_Handle)
            CloseLibrary(m_Handle);
    }

    DynamicLibrary::DynamicLibrary(DynamicLibrary&& other) noexcept
        : m_Handle(std::exchange(other.m_Handle, nullptr))
    {
    }

    DynamicLibrary& DynamicLibrary::operator=(DynamicLibrary&& other) noexcept
    {
        // other's destructor unloads whatever we had loaded before.
        std::swap(m_Handle, other.m_Handle);
        return *this;
    }

    void* DynamicLibrary::GetSymbol(const char* name) const
    {
        if (!m_Handle)
            return nullptr;

#ifdef _WIN32
        return reinterpret_cast<void*>(GetProcAddress(static_cast<HMODULE>(m_Handle), name));
#else
        return dlsym(m_Handle, name);
#endif
    }
}