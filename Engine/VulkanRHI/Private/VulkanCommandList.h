#pragma once

#include "VulkanBuffer.h"
#include "VulkanPipeline.h"
#include "VulkanQueue.h"
#include "VulkanTexture.h"

#include <Quest/RHI/CommandList.h>

#include <memory>
#include <unordered_map>
#include <unordered_set>

namespace Quest
{
    class VulkanCommandList final : public CommandList
    {
    public:
        VulkanCommandList(const VulkanContext& context, VulkanQueue& queue) : m_Context(context), m_Queue(queue) {}
        ~VulkanCommandList() override;

        void Begin() override;
        void End() override;

        void BeginRendering(const RenderingDesc& desc) override;
        void EndRendering() override;

        void SetViewport(const Rect& viewport) override;
        void SetScissor(const Rect& scissor) override;
        void Draw(const DrawDesc& desc) override;

        void Dispatch(const DispatchDesc& desc) override;
        void CopyBuffer(Buffer* destination, uint64_t destinationOffset, Buffer* source, uint64_t sourceOffset,
                        uint64_t size) override;

        void UploadBuffer(Buffer* buffer, std::span<const std::byte> data, uint64_t offset) override;
        void UploadTexture(Texture* texture, std::span<const std::byte> data, uint32_t mipLevel) override;

        // Must be the first use of a new texture. End then moves it to its resting state.
        void InitializeTexture(VulkanTexture* texture);

        // Hands over the recorded commands for submitting
        std::unique_ptr<TrackedCommandBuffer> TakeBuffer() { return std::move(m_Buffer); }

    private:
        // Keeps a resource alive until the GPU has finished with it
        void Track(RefCounted* resource);

        // Moves a texture to the state that a command needs. Discard drops its old contents.
        void RequireState(VulkanTexture* texture, TextureState state, bool discard = false);
        void Transition(VulkanTexture* texture, TextureState before, TextureState after, bool discard = false);

        // Makes buffers safe to use. Call before any command that reads them, or with willWrite if it writes to them.
        void SyncBuffers(bool willWrite);

        // Returns false if a binding is missing or has the wrong type
        bool Bind(const VulkanPipeline& pipeline, const ResourceBindings& bindings, const PushConstants& constants);

        const VulkanContext& m_Context;
        VulkanQueue& m_Queue;

        // Null until Begin, and again after submitting
        std::unique_ptr<TrackedCommandBuffer> m_Buffer;

        // All of these start over in Begin
        std::unordered_set<RefCounted*> m_Tracked;
        std::unordered_map<VulkanTexture*, TextureState> m_TextureStates; // Missing means it's in its resting state
        bool m_BuffersWritten = false;
        VkPipeline m_BoundPipeline = VK_NULL_HANDLE;
    };
}