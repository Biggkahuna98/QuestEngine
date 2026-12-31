quest_add_module(Platform
    PUBLIC_DEPENDENCIES Quest::Core
    PRIVATE_DEPENDENCIES SDL3::SDL3-shared Quest::ImGui
)

target_sources(QuestPlatform PRIVATE
        ${CMAKE_SOURCE_DIR}/ThirdParty/Engine/imgui/backends/imgui_impl_sdl3.cpp
)

if (WIN32)
    # Put SDL3.dll next to the exe
    add_custom_command(TARGET QuestPlatform POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:SDL3::SDL3-shared> ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
    )
endif()