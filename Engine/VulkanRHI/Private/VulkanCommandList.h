#pragma once

#include "VulkanQueue.h"

#include <Quest/RHI/CommandList.h>
#include "VulkanTexture.h"
#include "VulkanPipeline.h"

#include <memory>
#include <unordered_map>

namespace Quest
{
    class VulkanCommandList final : public CommandList
    {
    public:
        explicit VulkanCommandList(VulkanQueue& queue) : m_Queue(queue) {}
        ~VulkanCommandList() override;

        void Begin() override;
        void End() override;
        //void TransitionTexture(Texture* texture, TextureState before, TextureState after) override;
        void BeginRendering(Texture* target, const Color& clearColor) override;
        void EndRendering() override;

        void SetPipeline(GraphicsPipeline* pipeline) override;
        void Draw(uint32_t vertexCount) override;

        // Hands over the recorded commands for submitting
        std::unique_ptr<TrackedCommandBuffer> TakeBuffer() { return std::move(m_Buffer); }

    private:
        // Keeps a resource alive until the GPU has finished with it
        void Track(RefCounted* resource);

        VulkanQueue& m_Queue;

        // Null until Begin, and again after submitting
        std::unique_ptr<TrackedCommandBuffer> m_Buffer;

        // Moves a texture to the state that a command needs
        void RequireState(VulkanTexture* texture, TextureState state);
        void Transition(VulkanTexture* texture, TextureState before, TextureState after);

        // The current state of every texture used since Begin
        std::unordered_map<VulkanTexture*, TextureState> m_TextureStates;
    };
}