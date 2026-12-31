#include "VulkanCommandList.h"

#include "VulkanSampler.h"

#include <Quest/Core/Assert.h>

#include <algorithm>
#include <utility>

namespace Quest
{
    namespace
    {
        struct StateInfo
        {
            VkPipelineStageFlags2 stage;
            VkAccessFlags2 access;
            VkImageLayout layout;
        };

        StateInfo GetStateInfo(TextureState state)
        {
            switch (state)
            {
                case TextureState::RenderTarget:
                    return {
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                        VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                    };
                case TextureState::DepthTarget:
                    return {
                        VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                    };
                case TextureState::ShaderRead:
                    return {
                        VK_PIPELINE_STAGE_2_VERTEX_SHADER_BIT | VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT |
                            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    };
                case TextureState::ShaderWrite:
                    return {
                        VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,
                        VK_ACCESS_2_SHADER_STORAGE_READ_BIT | VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                        VK_IMAGE_LAYOUT_GENERAL,
                    };
                case TextureState::CopyDestination:
                    return {
                        VK_PIPELINE_STAGE_2_COPY_BIT,
                        VK_ACCESS_2_TRANSFER_WRITE_BIT,
                        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    };
                case TextureState::Present:
                    // The swapchain hands us the image at this stage
                    return {
                        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                        VK_ACCESS_2_NONE,
                        VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                    };
                case TextureState::Undefined:
                    break;
            }
            return {VK_PIPELINE_STAGE_2_NONE, VK_ACCESS_2_NONE, VK_IMAGE_LAYOUT_UNDEFINED};
        }

        VkAttachmentLoadOp LoadOpToVulkan(LoadOp loadOp)
        {
            switch (loadOp)
            {
                case LoadOp::Clear: return VK_ATTACHMENT_LOAD_OP_CLEAR;
                case LoadOp::Load: return VK_ATTACHMENT_LOAD_OP_LOAD;
                case LoadOp::DontCare: return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            }
            return VK_ATTACHMENT_LOAD_OP_CLEAR;
        }

        // Nullptr if the binding is empty or holds something else
        template <typename T>
        T* GetResource(const ResourceBinding& binding)
        {
            T* const* resource = std::get_if<T*>(&binding);
            return resource ? *resource : nullptr;
        }
    }

    VulkanCommandList::~VulkanCommandList()
    {
        if (m_Buffer)
            m_Queue.Recycle(std::move(m_Buffer));
    }

    void VulkanCommandList::Begin()
    {
        if (m_Buffer)
            m_Queue.Recycle(std::move(m_Buffer));

        m_Tracked.clear();
        m_TextureStates.clear();
        m_BuffersWritten = false;
        m_BoundPipeline = VK_NULL_HANDLE;
        m_Buffer = m_Queue.GetCommandBuffer();

        const VkCommandBufferBeginInfo beginInfo {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        };
        QUEST_VK_CHECK(vkBeginCommandBuffer(m_Buffer->commandBuffer, &beginInfo));
    }

    void VulkanCommandList::End()
    {
        // Leave everything how the next command list expects to find it
        SyncBuffers(false);
        for (const auto& [texture, state] : m_TextureStates)
        {
            if (state != texture->GetRestingState())
                Transition(texture, state, texture->GetRestingState());
        }
        m_TextureStates.clear();

        QUEST_VK_CHECK(vkEndCommandBuffer(m_Buffer->commandBuffer));
    }

        void VulkanCommandList::BeginRendering(const RenderingDesc& desc)
    {
        SyncBuffers(false);

        // Draws can't have barriers between them, so make every other texture readable now
        for (auto& [texture, state] : m_TextureStates)
        {
            const bool isTarget = texture == desc.depthTarget.texture ||
                                  std::ranges::contains(desc.colorTargets, texture, &ColorTarget::texture);
            if (!isTarget && state != texture->GetRestingState())
            {
                Transition(texture, state, texture->GetRestingState());
                state = texture->GetRestingState();
            }
        }

        Rect area;
        StaticVector<VkRenderingAttachmentInfo, MaxColorTargets> colorAttachments;
        for (const ColorTarget& target : desc.colorTargets)
        {
            auto* texture = static_cast<VulkanTexture*>(target.texture);
            RequireState(texture, TextureState::RenderTarget, target.loadOp != LoadOp::Load);

            const Color& clear = target.clearColor;
            colorAttachments.push_back({
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = texture->GetView(),
                .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
                .loadOp = LoadOpToVulkan(target.loadOp),
                .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
                .clearValue = {.color = {.float32 = {clear.r, clear.g, clear.b, clear.a}}},
            });
            area = {.width = texture->GetDesc().width, .height = texture->GetDesc().height};
        }

        VkRenderingAttachmentInfo depthAttachment {.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        if (desc.depthTarget.texture)
        {
            auto* texture = static_cast<VulkanTexture*>(desc.depthTarget.texture);
            RequireState(texture, TextureState::DepthTarget, desc.depthTarget.loadOp != LoadOp::Load);

            depthAttachment.imageView = texture->GetView();
            depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
            depthAttachment.loadOp = LoadOpToVulkan(desc.depthTarget.loadOp);
            depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
            depthAttachment.clearValue.depthStencil.depth = desc.depthTarget.clearDepth;
            area = {.width = texture->GetDesc().width, .height = texture->GetDesc().height};
        }

        const VkRenderingInfo renderingInfo {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea = {.extent = {area.width, area.height}},
            .layerCount = 1,
            .colorAttachmentCount = colorAttachments.size(),
            .pColorAttachments = colorAttachments.data(),
            .pDepthAttachment = desc.depthTarget.texture ? &depthAttachment : nullptr,
        };
        vkCmdBeginRendering(m_Buffer->commandBuffer, &renderingInfo);

        SetViewport(area);
        SetScissor(area);
    }

    void VulkanCommandList::EndRendering()
    {
        vkCmdEndRendering(m_Buffer->commandBuffer);
    }

    void VulkanCommandList::SetViewport(const Rect& rect)
    {
        // Vulkan's Y axis points down. The negative height flips it, so that up is positive as in D3D12.
        const auto height = static_cast<float>(rect.height);
        const VkViewport viewport {
            .x = static_cast<float>(rect.x),
            .y = static_cast<float>(rect.y) + height,
            .width = static_cast<float>(rect.width),
            .height = -height,
            .maxDepth = 1.0f,
        };
        vkCmdSetViewport(m_Buffer->commandBuffer, 0, 1, &viewport);
    }

    void VulkanCommandList::SetScissor(const Rect& rect)
    {
        const VkRect2D scissor {.offset = {rect.x, rect.y}, .extent = {rect.width, rect.height}};
        vkCmdSetScissor(m_Buffer->commandBuffer, 0, 1, &scissor);
    }

        void VulkanCommandList::Draw(const DrawDesc& desc)
    {
        const VkCommandBuffer commandBuffer = m_Buffer->commandBuffer;

        Track(desc.pipeline);
        if (!Bind(static_cast<VulkanGraphicsPipeline*>(desc.pipeline)->Get(), desc.bindings, desc.constants))
            return;

        for (uint32_t i = 0; i < desc.vertexBuffers.size(); i++)
        {
            Track(desc.vertexBuffers[i]);
            const VkBuffer buffer = static_cast<VulkanBuffer*>(desc.vertexBuffers[i])->GetBuffer();
            const VkDeviceSize offset = 0;
            vkCmdBindVertexBuffers(commandBuffer, i, 1, &buffer, &offset);
        }

        if (!desc.indexBuffer)
        {
            vkCmdDraw(commandBuffer, desc.count, desc.instanceCount, desc.first, desc.firstInstance);
            return;
        }

        Track(desc.indexBuffer);
        vkCmdBindIndexBuffer(commandBuffer, static_cast<VulkanBuffer*>(desc.indexBuffer)->GetBuffer(), 0,
                             desc.indexFormat == IndexFormat::Uint16 ? VK_INDEX_TYPE_UINT16 : VK_INDEX_TYPE_UINT32);
        vkCmdDrawIndexed(commandBuffer, desc.count, desc.instanceCount, desc.first, desc.vertexOffset,
                         desc.firstInstance);
    }

    void VulkanCommandList::Dispatch(const DispatchDesc& desc)
    {
        Track(desc.pipeline);
        const VulkanPipeline& pipeline = static_cast<VulkanComputePipeline*>(desc.pipeline)->Get();

        SyncBuffers(std::ranges::contains(pipeline.bindings, BindingType::RWStructuredBuffer));
        if (Bind(pipeline, desc.bindings, desc.constants))
            vkCmdDispatch(m_Buffer->commandBuffer, desc.groupCountX, desc.groupCountY, desc.groupCountZ);
    }

    void VulkanCommandList::CopyBuffer(Buffer* destination, uint64_t destinationOffset, Buffer* source,
                                       uint64_t sourceOffset, uint64_t size)
    {
        Track(destination);
        Track(source);
        SyncBuffers(true);

        const VkBufferCopy region {.srcOffset = sourceOffset, .dstOffset = destinationOffset, .size = size};
        vkCmdCopyBuffer(m_Buffer->commandBuffer, static_cast<VulkanBuffer*>(source)->GetBuffer(),
                        static_cast<VulkanBuffer*>(destination)->GetBuffer(), 1, &region);
    }

    void VulkanCommandList::UploadBuffer(Buffer* buffer, std::span<const std::byte> data, uint64_t offset)
    {
        // Tracking keeps the staging buffer alive until the copy is done
        const Ref<VulkanBuffer> staging = VulkanBuffer::CreateStaging(m_Context, data);
        if (staging)
            CopyBuffer(buffer, offset, staging.Get(), 0, data.size());
    }

    void VulkanCommandList::UploadTexture(Texture* texture, std::span<const std::byte> data, uint32_t mipLevel)
    {
        const Ref<VulkanBuffer> staging = VulkanBuffer::CreateStaging(m_Context, data);
        if (!staging)
            return;
        Track(staging.Get());

        auto* vulkanTexture = static_cast<VulkanTexture*>(texture);
        RequireState(vulkanTexture, TextureState::CopyDestination);

        const TextureDesc& desc = texture->GetDesc();
        const VkBufferImageCopy region {
            .imageSubresource = {
                .aspectMask = vulkanTexture->GetAspects(),
                .mipLevel = mipLevel,
                .layerCount = 1,
            },
            .imageExtent = {std::max(desc.width >> mipLevel, 1u), std::max(desc.height >> mipLevel, 1u), 1},
        };
        vkCmdCopyBufferToImage(m_Buffer->commandBuffer, staging->GetBuffer(), vulkanTexture->GetImage(),
                               VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
    }

    void VulkanCommandList::InitializeTexture(VulkanTexture* texture)
    {
        Track(texture);
        m_TextureStates[texture] = TextureState::Undefined;
    }

        void VulkanCommandList::Track(RefCounted* resource)
    {
        // Every resource goes through here first, so this catches a forgotten pipeline or buffer
        QUEST_ASSERT(resource);
        if (m_Tracked.insert(resource).second)
            m_Buffer->referencedResources.push_back(resource);
    }

    void VulkanCommandList::RequireState(VulkanTexture* texture, TextureState state, bool discard)
    {
        Track(texture);

        TextureState& current = m_TextureStates.try_emplace(texture, texture->GetRestingState()).first->second;

        // Reads can overlap. Writes need a barrier even in the same state, so that one finishes before the next starts.
        if (current == state && state == TextureState::ShaderRead)
            return;

        Transition(texture, current, state, discard);
        current = state;
    }

    void VulkanCommandList::Transition(VulkanTexture* texture, TextureState before, TextureState after, bool discard)
    {
        const StateInfo from = GetStateInfo(before);
        const StateInfo to = GetStateInfo(after);

        const VkImageMemoryBarrier2 barrier {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
            .srcStageMask = from.stage,
            .srcAccessMask = from.access,
            .dstStageMask = to.stage,
            .dstAccessMask = to.access,
            .oldLayout = discard ? VK_IMAGE_LAYOUT_UNDEFINED : from.layout,
            .newLayout = to.layout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = texture->GetImage(),
            .subresourceRange = {
                .aspectMask = texture->GetAspects(),
                .levelCount = VK_REMAINING_MIP_LEVELS,
                .layerCount = VK_REMAINING_ARRAY_LAYERS,
            },
        };
        const VkDependencyInfo dependencyInfo {
            .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
            .imageMemoryBarrierCount = 1,
            .pImageMemoryBarriers = &barrier,
        };
        vkCmdPipelineBarrier2(m_Buffer->commandBuffer, &dependencyInfo);
    }

    void VulkanCommandList::SyncBuffers(bool willWrite)
    {
        // Buffers have no layout, so one barrier can cover all of them.
        // A write also has to wait for earlier reads, which may be in another command list.
        if (m_BuffersWritten || willWrite)
        {
            const VkMemoryBarrier2 barrier {
                .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
                .srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                .dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
            };
            const VkDependencyInfo dependencyInfo {
                .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
                .memoryBarrierCount = 1,
                .pMemoryBarriers = &barrier,
            };
            vkCmdPipelineBarrier2(m_Buffer->commandBuffer, &dependencyInfo);
        }
        m_BuffersWritten = willWrite;
    }

        bool VulkanCommandList::Bind(const VulkanPipeline& pipeline, const ResourceBindings& bindings,
                                 const PushConstants& constants)
    {
        const VkCommandBuffer commandBuffer = m_Buffer->commandBuffer;

        VkDescriptorBufferInfo bufferInfos[MaxBindings];
        VkDescriptorImageInfo imageInfos[MaxBindings];
        StaticVector<VkWriteDescriptorSet, MaxBindings> writes;

        for (uint32_t i = 0; i < pipeline.bindings.size(); i++)
        {
            const BindingType type = pipeline.bindings[i];
            if (type == BindingType::None)
                continue;

            const ResourceBinding binding = i < bindings.size() ? bindings[i] : ResourceBinding();
            RefCounted* resource = nullptr;
            switch (type)
            {
                case BindingType::ConstantBuffer:
                case BindingType::StructuredBuffer:
                case BindingType::RWStructuredBuffer:
                    if (auto* buffer = static_cast<VulkanBuffer*>(GetResource<Buffer>(binding)))
                    {
                        resource = buffer;
                        bufferInfos[i] = {.buffer = buffer->GetBuffer(), .range = VK_WHOLE_SIZE};
                    }
                    break;

                case BindingType::Texture:
                case BindingType::RWTexture:
                    if (auto* texture = static_cast<VulkanTexture*>(GetResource<Texture>(binding)))
                    {
                        const TextureState state =
                            type == BindingType::Texture ? TextureState::ShaderRead : TextureState::ShaderWrite;

                        // For draws, BeginRendering already did this
                        if (pipeline.bindPoint == VK_PIPELINE_BIND_POINT_COMPUTE)
                            RequireState(texture, state);

                        resource = texture;
                        imageInfos[i] = {.imageView = texture->GetView(), .imageLayout = GetStateInfo(state).layout};
                    }
                    break;

                case BindingType::Sampler:
                    if (auto* sampler = static_cast<VulkanSampler*>(GetResource<Sampler>(binding)))
                    {
                        resource = sampler;
                        imageInfos[i] = {.sampler = sampler->GetSampler()};
                    }
                    break;

                case BindingType::None:
                    break;
            }

            if (!resource)
            {
                QUEST_ERROR(LogVulkan, "Binding {} is missing or has the wrong type, so the call was skipped", i);
                return false;
            }
            Track(resource);

            writes.push_back({
                .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
                .dstBinding = i,
                .descriptorCount = 1,
                .descriptorType = BindingTypeToVulkan(type),
                .pImageInfo = &imageInfos[i],
                .pBufferInfo = &bufferInfos[i],
            });
        }

        if (pipeline.pipeline != m_BoundPipeline)
        {
            vkCmdBindPipeline(commandBuffer, pipeline.bindPoint, pipeline.pipeline);
            m_BoundPipeline = pipeline.pipeline;
        }
        if (!writes.empty())
            vkCmdPushDescriptorSet(commandBuffer, pipeline.bindPoint, pipeline.layout, 0, writes.size(), writes.data());
        if (constants.size > 0)
            vkCmdPushConstants(commandBuffer, pipeline.layout, VK_SHADER_STAGE_ALL, 0, constants.size, constants.data);

        return true;
    }
}