#include "ApplicationModule.h"

#include <Quest/Core/Filesystem/Paths.h>
#include <Quest/Core/Log/Log.h>

#include <string>

static Quest::LogCategory LogApplicationModule{"ApplicationModule"};

#ifdef QUEST_STATIC_APPLICATION
extern "C" Quest::Application* QuestCreateApplication();
extern "C" void QuestDestroyApplication(Quest::Application* app);
#endif

ApplicationModule::ApplicationModule(std::string_view name)
{
#ifdef QUEST_STATIC_APPLICATION
    CreateFunction* create = &QuestCreateApplication;
    m_Destroy = &QuestDestroyApplication;
#else
    const std::string fileName = std::string(name) + std::string(Quest::DynamicLibraryExtension);
    m_Library = Quest::DynamicLibrary(Quest::GetExecutableDirectory() / fileName);
    if (!m_Library.IsLoaded())
        return;

    auto* create = m_Library.GetFunction<CreateFunction>("QuestCreateApplication");
    m_Destroy = m_Library.GetFunction<DestroyFunction>("QuestDestroyApplication");
    if (!create || !m_Destroy)
    {
        QUEST_ERROR(LogApplicationModule, "{} is not an Application. Is QUEST_IMPLEMENT_APPLICATION missing?", name);
        return;
    }
#endif

    QUEST_INFO(LogApplicationModule, "Starting {}", name);
    m_App = create();
    m_App->OnLoad();
}

ApplicationModule::~ApplicationModule()
{
    if (m_App)
    {
        m_App->OnUnload();
        m_Destroy(m_App);
    }
}
