#include <Quest/Core/Application.h>
#include <Quest/Core/Log/Log.h>

static Quest::LogCategory LogSandbox{"Sandbox"};

class SandboxApplication final : public Quest::Application
{
public:
    void OnLoad() override { QUEST_INFO(LogSandbox, "Loaded"); }
    void OnUpdate(float deltaTime) override { QUEST_INFO(LogSandbox, "Update: {:.4f}s", deltaTime); };
    void OnUnload() override { QUEST_INFO(LogSandbox, "Unloaded"); }
};

QUEST_IMPLEMENT_APPLICATION(SandboxApplication)