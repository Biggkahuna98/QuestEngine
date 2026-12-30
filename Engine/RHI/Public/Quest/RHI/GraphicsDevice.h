#pragma once

#include <Quest/Core/Memory/Ref.h>
#include <Quest/RHI/CommandList.h>
#include <Quest/RHI/Export.h>
#include <Quest/RHI/Swapchain.h>
#include <Quest/RHI/Pipeline.h>

#include <memory>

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

        // Slow, so create pipelines while loading. Returns nullptr on failure.
        virtual Ref<GraphicsPipeline> CreateGraphicsPipeline(const GraphicsPipelineDesc& desc) = 0;

        // Sends a recorded command list to the GPU. You can Begin it again right away.
        virtual void Submit(CommandList* commandList) = 0;
    };

    // Create a Window first. Returns nullptr on failure.
    QUEST_RHI_EXPORT std::unique_ptr<GraphicsDevice> CreateGraphicsDevice();
}