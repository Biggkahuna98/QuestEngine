#pragma once

namespace Quest
{
    // Every new application (consumer of the engine) must implement this.
    class Application
    {
    public:
        virtual ~Application() = default;
        virtual void OnLoad() = 0;
        virtual void OnUpdate(float deltaTime) = 0;
        virtual void OnUnload() = 0;
    };
}

#ifdef _WIN32
    #define QUEST_APPLICATION_EXPORT __declspec(dllexport)
#else
    #define QUEST_APPLICATION_EXPORT __attribute__((visibility("default")))
#endif

// Put this in exactly one .cpp of an application, outside any namespace.
#define QUEST_IMPLEMENT_APPLICATION(ApplicationClass)                                                \
    extern "C" QUEST_APPLICATION_EXPORT ::Quest::Application* QuestCreateApplication()                     \
    {                                                                                  \
        return new ApplicationClass();                                                        \
    }                                                                                  \
    extern "C" QUEST_APPLICATION_EXPORT void QuestDestroyApplication(::Quest::Application* application)           \
    {                                                                                  \
        delete application;                                                                   \
    }