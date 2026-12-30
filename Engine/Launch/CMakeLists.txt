add_executable(Launch Private/Main.cpp Private/ApplicationModule.h Private/ApplicationModule.cpp)
target_link_libraries(Launch PRIVATE Quest::Core Quest::Platform Quest::RHI)
target_compile_definitions(Launch PRIVATE QUEST_DEFAULT_APPLICATION="${QUEST_APPLICATION}")

if (QUEST_STATIC_MODULES)
    target_link_libraries(Launch PRIVATE ${QUEST_APPLICATION})
    target_compile_definitions(Launch PRIVATE QUEST_STATIC_APPLICATION)
else()
    # Build the game whenever Launch is built
    add_dependencies(Launch ${QUEST_APPLICATION} QuestVulkanRHI)
endif()

quest_add_shaders(Launch Triangle.slang)