quest_add_module(Engine
        PUBLIC_DEPENDENCIES Quest::Core Quest::Platform Quest::RHI Quest::ImGui
)

quest_add_shaders(QuestEngine Triangle.slang Pattern.slang Quads.slang ImGui.slang)