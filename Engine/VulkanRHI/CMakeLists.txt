quest_add_module(VulkanRHI
        PRIVATE_DEPENDENCIES Quest::Core Quest::Platform Quest::RHI Vulkan::Headers
)

# Loaded by file name at runtime, so use the same name on every OS.
set_target_properties(QuestVulkanRHI PROPERTIES PREFIX "")

if (ENABLE_DEVELOPER_MODE)
    target_compile_definitions(QuestVulkanRHI PRIVATE QUEST_VULKAN_VALIDATION)
endif()