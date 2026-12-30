#pragma once

#include "VulkanContext.h"

#include <Quest/Core/Memory/Ref.h>

#include <cstdint>
#include <deque>
#include <memory>
#include <vector>

namespace Quest
{
    struct TrackedCommandBuffer
    {
        VkCommandPool pool = VK_NULL_HANDLE;
        VkCommandBuffer commandBuffer = VK_NULL_HANDLE;

        // Everything the commands use, so none of it is destroyed too early
        std::vector<Ref<RefCounted>> referencedResources;

        // The timeline value that means the GPU has finished with this
        uint64_t submissionId = 0;
    };

    // Submits work to the GPU and tracks when it finishes
    class VulkanQueue
    {
    public:
        // Returns nullptr on failure
        static std::unique_ptr<VulkanQueue> Create(const VulkanContext& context);
        ~VulkanQueue();

        VulkanQueue(const VulkanQueue&) = delete;
        VulkanQueue& operator=(const VulkanQueue&) = delete;

        // Returns an empty command buffer, reusing a finished one if it can
        std::unique_ptr<TrackedCommandBuffer> GetCommandBuffer();

        // Takes back a command buffer that the GPU isn't using
        void Recycle(std::unique_ptr<TrackedCommandBuffer> buffer);

        // Makes the next Submit wait for a binary semaphore
        void WaitInNextSubmit(VkSemaphore semaphore, VkPipelineStageFlags2 stage);

        // Returns an ID to pass to Wait. The buffer can be null, to only wait and signal.
        uint64_t Submit(std::unique_ptr<TrackedCommandBuffer> buffer, VkSemaphore signalSemaphore = VK_NULL_HANDLE);

        // Blocks until the GPU finishes a submission
        void Wait(uint64_t submissionId);

        // Blocks until the GPU finishes everything
        void WaitIdle();

    private:
        explicit VulkanQueue(const VulkanContext& context) : m_Context(context) {}

        // Drops the refs of every command buffer that the GPU has finished
        void CollectGarbage();

        const VulkanContext& m_Context;

        VkSemaphore m_Timeline = VK_NULL_HANDLE;
        uint64_t m_LastSubmissionId = 0;

        std::vector<VkSemaphoreSubmitInfo> m_PendingWaits;
        std::deque<std::unique_ptr<TrackedCommandBuffer>> m_InFlight; // Oldest first
        std::vector<std::unique_ptr<TrackedCommandBuffer>> m_Free;
    };
}