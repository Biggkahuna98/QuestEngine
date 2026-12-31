#pragma once

#include "VulkanContext.h"

#include <Quest/RHI/Buffer.h>

#include <cstddef>
#include <span>

#include "VulkanBuffer.h"
#include "VulkanBuffer.h"

namespace Quest
{
    class VulkanBuffer final : public Buffer
    {
    public:
        static Ref<VulkanBuffer> CreateVulkanBuffer(const VulkanContext& context, const BufferDesc& desc);
        static Ref<VulkanBuffer> CreateStaging(const VulkanContext& context, std::span<const std::byte> data);

        ~VulkanBuffer() override;

        const BufferDesc& GetDesc() const override { return m_Desc; }

        VkBuffer GetBuffer() const { return m_Buffer; }
    private:
        VulkanBuffer(const VulkanContext& context, const BufferDesc& desc) :
            m_Context(context), m_Desc(desc) {}
        bool Allocate(VkBufferUsageFlags usage, VmaAllocationCreateFlags flags);

        const VulkanContext& m_Context;
        BufferDesc m_Desc;
        VkBuffer m_Buffer = VK_NULL_HANDLE;
        VmaAllocation m_Allocation = VK_NULL_HANDLE;
    };
}
