#include "VulkanGraphicsDevice.h"

#include <Quest/VulkanRHI/Export.h>

#include <utility>


namespace Quest
{
    VulkanGraphicsDevice::VulkanGraphicsDevice(std::unique_ptr<VulkanContext> context,
                                               std::unique_ptr<VulkanQueue> queue)
        : m_Context(std::move(context)), m_Queue(std::move(queue))
    {
    }

    std::unique_ptr<Swapchain> VulkanGraphicsDevice::CreateSwapchain(const Window& window)
    {
        return VulkanSwapchain::Create(*m_Context, *m_Queue, window);
    }

    Ref<CommandList> VulkanGraphicsDevice::CreateCommandList()
    {
        return MakeRef<VulkanCommandList>(*m_Context, *m_Queue);
    }

    Ref<Buffer> VulkanGraphicsDevice::CreateBuffer(const BufferDesc& desc, std::span<const std::byte> initialData)
    {
        Ref<VulkanBuffer> buffer = VulkanBuffer::CreateVulkanBuffer(*m_Context, desc);
        if (buffer && !initialData.empty())
        {
            const Ref<CommandList> commandList = CreateCommandList();
            commandList->Begin();
            commandList->UploadBuffer(buffer.Get(), initialData);
            commandList->End();
            Submit(commandList.Get());
        }
        return buffer;
    }

    Ref<Texture> VulkanGraphicsDevice::CreateTexture(const TextureDesc& desc, std::span<const std::byte> initialData)
    {
        Ref<VulkanTexture> texture = VulkanTexture::Create(*m_Context, desc);
        if (texture)
        {
            // Needed even without data, to move the texture to its resting state
            const Ref<VulkanCommandList> commandList = MakeRef<VulkanCommandList>(*m_Context, *m_Queue);
            commandList->Begin();
            commandList->InitializeTexture(texture.Get());
            if (!initialData.empty())
                commandList->UploadTexture(texture.Get(), initialData, 0);
            commandList->End();
            Submit(commandList.Get());
        }
        return texture;
    }

    Ref<Sampler> VulkanGraphicsDevice::CreateSampler(const SamplerDesc& desc)
    {
        return VulkanSampler::Create(*m_Context, desc);
    }

    Ref<GraphicsPipeline> VulkanGraphicsDevice::CreateGraphicsPipeline(const GraphicsPipelineDesc& desc)
    {
        return VulkanGraphicsPipeline::Create(*m_Context, desc);
    }

    Ref<ComputePipeline> VulkanGraphicsDevice::CreateComputePipeline(const ComputePipelineDesc& desc)
    {
        return VulkanComputePipeline::Create(*m_Context, desc);
    }

    void VulkanGraphicsDevice::Submit(CommandList* commandList)
    {
        m_Queue->Submit(static_cast<VulkanCommandList*>(commandList)->TakeBuffer());
    }
}

// RHI looks this up by name after loading the DLL
extern "C" QUEST_VULKANRHI_EXPORT Quest::GraphicsDevice* QuestCreateVulkanDevice()
{
    std::unique_ptr<Quest::VulkanContext> context = Quest::VulkanContext::Create();
    if (!context)
        return nullptr;

    std::unique_ptr<Quest::VulkanQueue> queue = Quest::VulkanQueue::Create(*context);
    if (!queue)
        return nullptr;

    return new Quest::VulkanGraphicsDevice(std::move(context), std::move(queue));
}