#include "VulkanQueue.h"

#include <utility>

namespace Quest
{
    std::unique_ptr<VulkanQueue> VulkanQueue::Create(const VulkanContext& context)
    {
        std::unique_ptr<VulkanQueue> queue(new VulkanQueue(context));

        const VkSemaphoreTypeCreateInfo typeInfo {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO,
            .semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE,
            .initialValue = 0,
        };
        const VkSemaphoreCreateInfo semaphoreInfo {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
            .pNext = &typeInfo,
        };
        if (!QUEST_VK_CHECK(vkCreateSemaphore(context.device, &semaphoreInfo, nullptr, &queue->m_Timeline)))
            return nullptr;

        context.SetDebugName(VK_OBJECT_TYPE_SEMAPHORE, queue->m_Timeline, "Submission Timeline");
        return queue;
    }

    VulkanQueue::~VulkanQueue()
    {
        // Moves every command buffer to m_Free
        WaitIdle();

        // Destroying a pool frees its command buffers
        for (const auto& buffer : m_Free)
            vkDestroyCommandPool(m_Context.device, buffer->pool, nullptr);

        vkDestroySemaphore(m_Context.device, m_Timeline, nullptr);
    }

    std::unique_ptr<TrackedCommandBuffer> VulkanQueue::GetCommandBuffer()
    {
        CollectGarbage();

        if (!m_Free.empty())
        {
            std::unique_ptr<TrackedCommandBuffer> buffer = std::move(m_Free.back());
            m_Free.pop_back();
            return buffer;
        }

        auto buffer = std::make_unique<TrackedCommandBuffer>();

        const VkCommandPoolCreateInfo poolInfo {
            .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            .flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT,
            .queueFamilyIndex = m_Context.graphicsQueueFamily,
        };
        QUEST_VK_CHECK(vkCreateCommandPool(m_Context.device, &poolInfo, nullptr, &buffer->pool));

        const VkCommandBufferAllocateInfo allocateInfo {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = buffer->pool,
            .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = 1,
        };
        QUEST_VK_CHECK(vkAllocateCommandBuffers(m_Context.device, &allocateInfo, &buffer->commandBuffer));

        return buffer;
    }

    void VulkanQueue::Recycle(std::unique_ptr<TrackedCommandBuffer> buffer)
    {
        buffer->referencedResources.clear();
        QUEST_VK_CHECK(vkResetCommandPool(m_Context.device, buffer->pool, 0));
        m_Free.push_back(std::move(buffer));
    }

    void VulkanQueue::WaitInNextSubmit(VkSemaphore semaphore, VkPipelineStageFlags2 stage)
    {
        m_PendingWaits.push_back({
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore = semaphore,
            .stageMask = stage,
        });
    }

    uint64_t VulkanQueue::Submit(std::unique_ptr<TrackedCommandBuffer> buffer, VkSemaphore signalSemaphore)
    {
        const uint64_t submissionId = ++m_LastSubmissionId;

        const VkCommandBufferSubmitInfo bufferInfo {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
            .commandBuffer = buffer ? buffer->commandBuffer : VK_NULL_HANDLE,
        };

        const VkSemaphoreSubmitInfo signals[] = {
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                .semaphore = m_Timeline,
                .value = submissionId,
                .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            },
            {
                .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
                .semaphore = signalSemaphore,
                .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            },
        };

        const VkSubmitInfo2 submitInfo {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
            .waitSemaphoreInfoCount = static_cast<uint32_t>(m_PendingWaits.size()),
            .pWaitSemaphoreInfos = m_PendingWaits.data(),
            .commandBufferInfoCount = buffer ? 1u : 0u,
            .pCommandBufferInfos = &bufferInfo,
            .signalSemaphoreInfoCount = signalSemaphore ? 2u : 1u,
            .pSignalSemaphoreInfos = signals,
        };
        QUEST_VK_CHECK(vkQueueSubmit2(m_Context.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE));
        m_PendingWaits.clear();

        if (buffer)
        {
            buffer->submissionId = submissionId;
            m_InFlight.push_back(std::move(buffer));
        }

        return submissionId;
    }

    void VulkanQueue::Wait(uint64_t submissionId)
    {
        const VkSemaphoreWaitInfo waitInfo {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO,
            .semaphoreCount = 1,
            .pSemaphores = &m_Timeline,
            .pValues = &submissionId,
        };
        QUEST_VK_CHECK(vkWaitSemaphores(m_Context.device, &waitInfo, UINT64_MAX));
    }

    void VulkanQueue::WaitIdle()
    {
        QUEST_VK_CHECK(vkQueueWaitIdle(m_Context.graphicsQueue));
        CollectGarbage();
    }

    void VulkanQueue::CollectGarbage()
    {
        uint64_t finishedId = 0;
        QUEST_VK_CHECK(vkGetSemaphoreCounterValue(m_Context.device, m_Timeline, &finishedId));

        while (!m_InFlight.empty() && m_InFlight.front()->submissionId <= finishedId)
        {
            std::unique_ptr<TrackedCommandBuffer> buffer = std::move(m_InFlight.front());
            m_InFlight.pop_front();
            Recycle(std::move(buffer));
        }
    }
}