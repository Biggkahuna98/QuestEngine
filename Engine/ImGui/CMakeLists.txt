quest_add_module(ImGui)

set(imgui_dir ${CMAKE_SOURCE_DIR}/ThirdParty/Engine/imgui)

target_sources(QuestImGui PRIVATE
    ${imgui_dir}/imgui.cpp
    ${imgui_dir}/imgui_demo.cpp
    ${imgui_dir}/imgui_draw.cpp
    ${imgui_dir}/imgui_tables.cpp
    ${imgui_dir}/imgui_widgets.cpp
)
target_include_directories(QuestImGui SYSTEM PUBLIC ${imgui_dir})

# Everything that includes imgui.h has to see the same settings
target_compile_definitions(QuestImGui PUBLIC IMGUI_USER_CONFIG="Quest/ImGui/ImGuiConfig.h")