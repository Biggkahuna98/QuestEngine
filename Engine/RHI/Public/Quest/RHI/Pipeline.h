#pragma once

#include <Quest/Core/Memory/Ref.h>
#include <Quest/RHI/RHICommon.h>

#include <cstddef>
#include <span>

namespace Quest
{
    struct GraphicsPipelineDesc
    {
        // A compiled shader file with both entry points. Not used after the pipeline is created.
        std::span<const std::byte> shaderCode;
        const char* vertexEntry = "VertexMain";
        const char* fragmentEntry = "FragmentMain";

        // Must match the texture you render to
        Format colorFormat = Format::Unknown;
    };

    // The shaders and fixed settings for a draw call
    class GraphicsPipeline : public RefCounted
    {
    };
}