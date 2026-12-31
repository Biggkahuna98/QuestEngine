#pragma once

#include <Quest/Core/Memory/Ref.h>
#include <Quest/RHI/Buffer.h>
#include <Quest/RHI/CommandList.h>
#include <Quest/RHI/Export.h>
#include <Quest/RHI/Pipeline.h>
#include <Quest/RHI/Sampler.h>
#include <Quest/RHI/Swapchain.h>
#include <Quest/RHI/Texture.h>

#include <cstddef>
#include <memory>
#include <span>

namespace Quest
{
    class Window;

    class GraphicsDevice
    {
    public:
        virtual ~GraphicsDevice() = default;

        // The window must outlive the swapchain. Returns nullptr on failure.
        virtual std::unique_ptr<Swapchain> CreateSwapchain(const Window& window) = 0;

        virtual Ref<CommandList> CreateCommandList() = 0;

        // These return nullptr on failure.
        // The initial data is copied right away. For a texture, it fills the first mip.
        virtual Ref<Buffer> CreateBuffer(const BufferDesc& desc, std::span<const std::byte> initialData = {}) = 0;
        virtual Ref<Texture> CreateTexture(const TextureDesc& desc, std::span<const std::byte> initialData = {}) = 0;
        virtual Ref<Sampler> CreateSampler(const SamplerDesc& desc) = 0;

        // Slow, so create pipelines while loading. These return nullptr on failure.
        virtual Ref<GraphicsPipeline> CreateGraphicsPipeline(const GraphicsPipelineDesc& desc) = 0;
        virtual Ref<ComputePipeline> CreateComputePipeline(const ComputePipelineDesc& desc) = 0;

        // Sends a recorded command list to the GPU. You can Begin it again right away.
        virtual void Submit(CommandList* commandList) = 0;
    };

    // Create a Window first. Returns nullptr on failure.
    QUEST_RHI_EXPORT std::unique_ptr<GraphicsDevice> CreateGraphicsDevice();
}