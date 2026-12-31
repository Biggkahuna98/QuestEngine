#include <Quest/Engine/Application.h>
#include <Quest/Core/Log/Log.h>

#include <imgui.h>

static Quest::LogCategory LogSandbox{"Sandbox"};

class SandboxApplication final : public Quest::Application
{
public:
    void OnLoad() override { QUEST_INFO(LogSandbox, "Loaded"); }
    void OnUpdate(float deltaTime) override
    {
        ImGui::ShowDemoWindow();
        ++m_Frames;
        m_Elapsed += deltaTime;
        if (m_Elapsed >= 1.0f)
        {
            QUEST_INFO(LogSandbox, "{} updates in the last second", m_Frames);
            m_Frames = 0;
            m_Elapsed = 0.0f;
        }
    };
    void OnUnload() override { QUEST_INFO(LogSandbox, "Unloaded"); }
private:
    int m_Frames = 0;
    float m_Elapsed = 0.0f;
};

QUEST_IMPLEMENT_APPLICATION(SandboxApplication)