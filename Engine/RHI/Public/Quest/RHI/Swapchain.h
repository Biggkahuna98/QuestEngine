#pragma once

#include "RHICommon.h"
#include <Quest/RHI/Texture.h>

namespace Quest
{
    class Swapchain
    {
    public:
        virtual ~Swapchain() = default;

        // Returns nullptr when there is nothing to draw to, such as a minimized window.
        // Skip the frame when that happens, and don't call Present.
        virtual Texture* AcquireNextTexture() = 0;

        // Shows the acquired texture, which must be in the Present state
        virtual void Present() = 0;

        virtual Format GetFormat() const = 0;
    };
}