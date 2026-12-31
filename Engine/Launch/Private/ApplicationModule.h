#pragma once

#include <Quest/Engine/Application.h>
#include <Quest/Core/Module/DynamicLibrary.h>

#include <string_view>

// Owns an application and the DLL it came from
class ApplicationModule
{
public:
    explicit ApplicationModule(std::string_view name);
    ~ApplicationModule();

    ApplicationModule(const ApplicationModule&) = delete;
    ApplicationModule& operator=(const ApplicationModule&) = delete;

    // Returns nullptr if the application couldn't be loaded
    Quest::Application* GetApplication() const { return m_App; }
private:
    using CreateFunction = Quest::Application*();
    using DestroyFunction = void(Quest::Application*);

    Quest::DynamicLibrary m_Library;
    DestroyFunction* m_Destroy = nullptr;
    Quest::Application* m_App = nullptr;
};