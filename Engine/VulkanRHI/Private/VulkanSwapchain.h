#pragma once

#include "VulkanQueue.h"
#include "VulkanTexture.h"

#include <Quest/Platform/Window.h>
#include <Quest/RHI/Swapchain.h>

#include <array>
#include <memory>
#include <vector>

namespace Quest
{
    class VulkanSwapchain final : public Swapchain
    {
    public:
        // Returns nullptr on failure
        static std::unique_ptr<VulkanSwapchain> Create(const VulkanContext& context, VulkanQueue& queue,
                                                       const Window& window);
        ~VulkanSwapchain() override;

        Texture* AcquireNextTexture() override;
        void Present() override;

        Format GetFormat() const override { return m_Format;}

    private:
        // How many frames the CPU may work on before the GPU finishes the first
        static constexpr uint32_t MaxFramesInFlight = 2;

        struct Frame
        {
            VkSemaphore imageAcquired = VK_NULL_HANDLE;
            uint64_t submissionId = 0;
        };

        VulkanSwapchain(const VulkanContext& context, VulkanQueue& queue, const Window& window)
            : m_Context(context), m_Queue(queue), m_Window(window)
        {
        }

        // Returns false if it can't be created right now, such as while minimized
        bool Recreate();
        void DestroyImages();
        bool PickFormat();

        const VulkanContext& m_Context;
        VulkanQueue& m_Queue;
        const Window& m_Window;

        VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
        VkSwapchainKHR m_Swapchain = VK_NULL_HANDLE;
        Format m_Format = Format::Unknown;
        WindowSize m_WindowSize;
        bool m_NeedsRecreate = true;

        // One of each per swapchain image
        std::vector<Ref<VulkanTexture>> m_Textures;
        std::vector<VkSemaphore> m_RenderFinished;
        uint32_t m_ImageIndex = 0;

        std::array<Frame, MaxFramesInFlight> m_Frames;
        uint32_t m_FrameIndex = 0;
    };
}