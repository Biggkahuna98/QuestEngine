#include "VulkanBuffer.h"

namespace Quest
{
    namespace
    {
        VkBufferUsageFlags UsageToVulkan(BufferUsage usage)
        {
            // Any buffer can be uploaded to or copied from
            VkBufferUsageFlags flags = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
            if (HasFlag(usage, BufferUsage::Vertex))
                flags |= VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
            if (HasFlag(usage, BufferUsage::Index))
                flags |= VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
            if (HasFlag(usage, BufferUsage::Uniform))
                flags |= VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
            if (HasFlag(usage, BufferUsage::Storage))
                flags |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
            return flags;
        }
    }

    Ref<VulkanBuffer> VulkanBuffer::CreateVulkanBuffer(const VulkanContext& context, const BufferDesc& desc)
    {
        Ref<VulkanBuffer> buffer(new VulkanBuffer(context, desc));
        if (!buffer->Allocate(UsageToVulkan(desc.usage), 0))
            return nullptr;
        return buffer;
    }

    Ref<VulkanBuffer> VulkanBuffer::CreateStaging(const VulkanContext& context, std::span<const std::byte> data)
    {
        Ref<VulkanBuffer> buffer(new VulkanBuffer(context, {.debugName = "Staging", .size = data.size()}));
        if (!buffer->Allocate(VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT))
            return nullptr;

        // Maps the memory, copies, and flushes if the memory needs it
        if (!QUEST_VK_CHECK(vmaCopyMemoryToAllocation(context.allocator, data.data(), buffer->m_Allocation, 0, data.size())))
            return nullptr;
        return buffer;
    }

    VulkanBuffer::~VulkanBuffer()
    {
        vmaDestroyBuffer(m_Context.allocator, m_Buffer, m_Allocation);
    }

    bool VulkanBuffer::Allocate(VkBufferUsageFlags usage, VmaAllocationCreateFlags flags)
    {
        const VkBufferCreateInfo bufferInfo {
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = m_Desc.size,
            .usage = usage,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE
        };

        const VmaAllocationCreateInfo allocInfo {
            .flags = flags,
            .usage = VMA_MEMORY_USAGE_AUTO
        };

        if (!QUEST_VK_CHECK(vmaCreateBuffer(m_Context.allocator, &bufferInfo, &allocInfo, &m_Buffer, &m_Allocation, nullptr)))
            return false;

        m_Context.SetDebugName(VK_OBJECT_TYPE_BUFFER, m_Buffer, m_Desc.debugName);
        vmaSetAllocationName(m_Context.allocator, m_Allocation, m_Desc.debugName.c_str());
        return true;
    }
}
