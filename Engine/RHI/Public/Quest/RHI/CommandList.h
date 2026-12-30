#pragma once

#include <Quest/Core/Memory/Ref.h>
#include <Quest/RHI/Texture.h>

#include "Pipeline.h"

namespace Quest
{
    // Linear, not sRGB
    struct Color
    {
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        float a = 1.0f;
    };

    // Records GPU work. Nothing runs until you submit it to the device.
    // Keeps every resource it uses alive until the GPU finishes.
    class CommandList : public RefCounted
    {
    public:
        // Starts over, dropping anything recorded but not submitted
        virtual void Begin() = 0;
        virtual void End() = 0;

        // Clears target
        virtual void BeginRendering(Texture* target, const Color& clearColor) = 0;
        virtual void EndRendering() = 0;

        virtual void SetPipeline(GraphicsPipeline* pipeline) = 0;
        virtual void Draw(uint32_t vertexCount) = 0;
    };
}