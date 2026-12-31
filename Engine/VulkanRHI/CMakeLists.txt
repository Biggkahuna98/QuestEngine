quest_add_module(VulkanRHI
        PRIVATE_DEPENDENCIES Quest::Core Quest::Platform Quest::RHI Vulkan::Headers
)

find_path(VOLK_INCLUDE_DIR volk.h
    HINTS ${Vulkan_INCLUDE_DIRS}
    PATH_SUFFIXES Volk volk
    REQUIRED
)
target_include_directories(QuestVulkanRHI PRIVATE ${VOLK_INCLUDE_DIR})
target_compile_definitions(QuestVulkanRHI PRIVATE VK_NO_PROTOTYPES)

find_path(VMA_INCLUDE_DIR vk_mem_alloc.h
        HINTS ${Vulkan_INCLUDE_DIRS}
        PATH_SUFFIXES vma
        REQUIRED
)
target_include_directories(QuestVulkanRHI SYSTEM PRIVATE ${VOLK_INCLUDE_DIR} ${VMA_INCLUDE_DIR})

# Loaded by file name at runtime, so use the same name on every OS.
set_target_properties(QuestVulkanRHI PROPERTIES PREFIX "")

if (ENABLE_DEVELOPER_MODE)
    target_compile_definitions(QuestVulkanRHI PRIVATE QUEST_VULKAN_VALIDATION)
endif()