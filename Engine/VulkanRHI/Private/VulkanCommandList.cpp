#include "VulkanCommandList.h"

#include "VulkanTexture.h"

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
                case TextureState::Present:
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

        m_TextureStates.clear();
        m_Buffer = m_Queue.GetCommandBuffer();

        const VkCommandBufferBeginInfo beginInfo {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        };
        QUEST_VK_CHECK(vkBeginCommandBuffer(m_Buffer->commandBuffer, &beginInfo));
    }

    void VulkanCommandList::End()
    {
        // Leave every texture how the next command list expects to find it
        for (const auto& [texture, state] : m_TextureStates)
            Transition(texture, state, texture->GetRestingState());
        m_TextureStates.clear();

        QUEST_VK_CHECK(vkEndCommandBuffer(m_Buffer->commandBuffer));
    }

    void VulkanCommandList::Transition(VulkanTexture* texture, TextureState before, TextureState after)
    {
        StateInfo from = GetStateInfo(before);
        const StateInfo to = GetStateInfo(after);

        // Wait for whatever used this stage last, including the swapchain handing us the image
        if (before == TextureState::Undefined)
            from.stage = to.stage;

        const VkImageMemoryBarrier2 barrier {
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
            .srcStageMask = from.stage,
            .srcAccessMask = from.access,
            .dstStageMask = to.stage,
            .dstAccessMask = to.access,
            .oldLayout = from.layout,
            .newLayout = to.layout,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .image = texture->GetImage(),
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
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

    void VulkanCommandList::BeginRendering(Texture* target, const Color& clearColor)
    {
        //Track(target);
        auto* texture = static_cast<VulkanTexture*>(target);
        RequireState(texture, TextureState::RenderTarget);

        const VkRenderingAttachmentInfo colorAttachment {
            .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
            .imageView = texture->GetView(),
            .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue = {.color = {.float32 = {clearColor.r, clearColor.g, clearColor.b, clearColor.a}}},
        };
        const VkRenderingInfo renderingInfo {
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea = {.extent = {target->GetDesc().width, target->GetDesc().height}},
            .layerCount = 1,
            .colorAttachmentCount = 1,
            .pColorAttachments = &colorAttachment,
        };
        vkCmdBeginRendering(m_Buffer->commandBuffer, &renderingInfo);

        // Vulkan's Y axis points down. The negative height flips it, so that up is positive as in D3D12.
        const auto width = static_cast<float>(target->GetDesc().width);
        const auto height = static_cast<float>(target->GetDesc().height);
        const VkViewport viewport {.y = height, .width = width, .height = -height, .maxDepth = 1.0f};
        vkCmdSetViewport(m_Buffer->commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(m_Buffer->commandBuffer, 0, 1, &renderingInfo.renderArea);
    }

    void VulkanCommandList::EndRendering()
    {
        vkCmdEndRendering(m_Buffer->commandBuffer);
    }

    void VulkanCommandList::SetPipeline(GraphicsPipeline* pipeline)
    {
        Track(pipeline);
        vkCmdBindPipeline(m_Buffer->commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, static_cast<VulkanGraphicsPipeline*>(pipeline)->GetPipeline());
    }

    void VulkanCommandList::Draw(uint32_t vertexCount)
    {
        vkCmdDraw(m_Buffer->commandBuffer, vertexCount, 1, 0, 0);
    }

    void VulkanCommandList::Track(RefCounted* resource)
    {
        // The same resource is often used several times in a row
        auto& resources = m_Buffer->referencedResources;
        if (resources.empty() || resources.back().Get() != resource)
            resources.push_back(resource);
    }

    void VulkanCommandList::RequireState(VulkanTexture* texture, TextureState state)
    {
        Track(texture);

        // Rendering clears the texture, so its contents before the first use don't matter
        TextureState& current = m_TextureStates.try_emplace(texture, TextureState::Undefined).first->second;

        // Also when the state is the same, so one pass finishes writing before the next starts
        Transition(texture, current, state);
        current = state;
    }
}