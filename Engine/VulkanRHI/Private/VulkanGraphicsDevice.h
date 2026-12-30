#pragma once

#include "VulkanContext.h"

#include <Quest/RHI/GraphicsDevice.h>

#include <memory>

namespace Quest
{
    class VulkanGraphicsDevice final : public GraphicsDevice
    {
    public:
        explicit VulkanGraphicsDevice(std::unique_ptr<VulkanContext> context);
        ~VulkanGraphicsDevice();

    private:
        std::unique_ptr<VulkanContext> m_Context;
    };
}