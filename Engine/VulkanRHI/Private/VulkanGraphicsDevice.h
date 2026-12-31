#pragma once

#include "VulkanContext.h"
#include "VulkanQueue.h"
#include "VulkanSwapchain.h"
#include "VulkanCommandList.h"
#include "VulkanPipeline.h"
#include "VulkanBuffer.h"
#include "VulkanSampler.h"
#include "VulkanTexture.h"

#include <Quest/RHI/GraphicsDevice.h>

#include <memory>

namespace Quest
{
    class VulkanGraphicsDevice final : public GraphicsDevice
    {
    public:
        VulkanGraphicsDevice(std::unique_ptr<VulkanContext> context, std::unique_ptr<VulkanQueue> queue);

        std::unique_ptr<Swapchain> CreateSwapchain(const Window& window) override;
        Ref<CommandList> CreateCommandList() override;
        Ref<Buffer> CreateBuffer(const BufferDesc& desc, std::span<const std::byte> initialData) override;
        Ref<Texture> CreateTexture(const TextureDesc& desc, std::span<const std::byte> initialData) override;
        Ref<Sampler> CreateSampler(const SamplerDesc& desc) override;
        Ref<GraphicsPipeline> CreateGraphicsPipeline(const GraphicsPipelineDesc& desc) override;
        Ref<ComputePipeline> CreateComputePipeline(const ComputePipelineDesc& desc) override;

        void Submit(CommandList* commandList) override;

    private:
        // Destroyed in reverse order, so the queue goes before the context it uses
        std::unique_ptr<VulkanContext> m_Context;
        std::unique_ptr<VulkanQueue> m_Queue;
    };
}