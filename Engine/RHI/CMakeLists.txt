quest_add_module(RHI
        PUBLIC_DEPENDENCIES Quest::Core
)

if (QUEST_STATIC_MODULES)
    target_link_libraries(QuestRHI PRIVATE Quest::VulkanRHI)
    target_compile_definitions(QuestRHI PRIVATE QUEST_STATIC_RHI)
endif()