#include "VulkanGraphicsDevice.h"

#include <Quest/VulkanRHI/Export.h>

#include <utility>

namespace Quest
{
    VulkanGraphicsDevice::VulkanGraphicsDevice(std::unique_ptr<VulkanContext> context)
        : m_Context(std::move(context))
    {
    }

    VulkanGraphicsDevice::~VulkanGraphicsDevice()
    {
        // The GPU may still be using what the other members are about to destroy
        QUEST_VK_CHECK(vkDeviceWaitIdle(m_Context->device));
    }
}

// RHI looks this up by name after loading the DLL
extern "C" QUEST_VULKANRHI_EXPORT Quest::GraphicsDevice* QuestCreateVulkanDevice()
{
    std::unique_ptr<Quest::VulkanContext> context = Quest::VulkanContext::Create();
    if (!context)
        return nullptr;

    return new Quest::VulkanGraphicsDevice(std::move(context));
}