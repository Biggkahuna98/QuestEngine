#pragma once

#include <Quest/Core/Containers/StaticVector.h>
#include <Quest/Core/Memory/Ref.h>
#include <Quest/RHI/ShaderBindings.h>
#include <Quest/RHI/RHICommon.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

namespace Quest
{
    inline constexpr uint32_t MaxVertexBuffers = 4;
    inline constexpr uint32_t MaxVertexAttributes = 8;
    inline constexpr uint32_t MaxColorTargets = 8;

    struct VertexBufferLayout
    {
        uint32_t stride = 0; // Bytes from one element to the next
        bool perInstance = false; // Move to the next element per instance, instead of per vertex
    };

    struct VertexAttribute
    {
        Format format = Format::Unknown;
        uint32_t offset = 0;
        uint32_t buffer = 0; // Index into vertexBuffers
    };

    // How new colors combine with what's already in the target
    enum class BlendMode
    {
        Opaque, // Replace it
        Alpha,  // Mix by the new color's alpha
    };

    struct GraphicsPipelineDesc
    {
        std::string debugName;

        // A compiled shader file with both entry points. Not used after the pipeline is created.
        std::span<const std::byte> shaderCode;
        const char* vertexEntry = "VertexMain";
        const char* fragmentEntry = "FragmentMain";

        // In the order the shader declares them
        BindingTypes bindings;

        // Attributes are in the order of the vertex shader's inputs
        StaticVector<VertexBufferLayout, MaxVertexBuffers> vertexBuffers;
        StaticVector<VertexAttribute, MaxVertexAttributes> vertexAttributes;

        // Must match the textures you render to
        StaticVector<Format, MaxColorTargets> colorFormats;
        BlendMode blendMode = BlendMode::Opaque; // Used for every color target
        Format depthFormat = Format::Unknown; // Unknown turns off the depth test
        bool depthWrite = true;
    };

    struct ComputePipelineDesc
    {
        std::string debugName;
        std::span<const std::byte> shaderCode;
        const char* entry = "ComputeMain";
        BindingTypes bindings;
    };

    // The shaders and fixed settings for a draw call
    class GraphicsPipeline : public RefCounted
    {
    };

    // The shader for a dispatch
    class ComputePipeline : public RefCounted
    {
    };
}