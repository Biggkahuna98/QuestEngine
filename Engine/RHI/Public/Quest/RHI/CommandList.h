#pragma once

#include <Quest/Core/Containers/StaticVector.h>
#include <Quest/Core/Memory/Ref.h>
#include <Quest/RHI/ShaderBindings.h>
#include <Quest/RHI/Buffer.h>
#include <Quest/RHI/Pipeline.h>
#include <Quest/RHI/Texture.h>

#include <cstddef>
#include <cstdint>
#include <span>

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

    // In pixels, from the top left
    struct Rect
    {
        int32_t x = 0;
        int32_t y = 0;
        uint32_t width = 0;
        uint32_t height = 0;
    };

    // What happens to the old contents of a texture when rendering begins
    enum class LoadOp
    {
        Clear,
        Load,
        DontCare, // Every pixel gets drawn over anyway
    };

    struct ColorTarget
    {
        Texture* texture = nullptr;
        LoadOp loadOp = LoadOp::Clear;
        Color clearColor;
    };

    struct DepthTarget
    {
        Texture* texture = nullptr;
        LoadOp loadOp = LoadOp::Clear;
        float clearDepth = 1.0f;
    };

    // Every target must be the same size
    struct RenderingDesc
    {
        StaticVector<ColorTarget, MaxColorTargets> colorTargets;
        DepthTarget depthTarget;
    };

    enum class IndexFormat
    {
        Uint16,
        Uint32,
    };

    // Everything that one draw call needs
    struct DrawDesc
    {
        GraphicsPipeline* pipeline = nullptr;

        // Both match the members of the same name in GraphicsPipelineDesc
        StaticVector<Buffer*, MaxVertexBuffers> vertexBuffers;
        ResourceBindings bindings;
        PushConstants constants;

        // Setting this makes it an indexed draw
        Buffer* indexBuffer = nullptr;
        IndexFormat indexFormat = IndexFormat::Uint32;

        // In indices for an indexed draw, otherwise in vertices
        uint32_t count = 0;
        uint32_t first = 0;
        int32_t vertexOffset = 0; // Added to every index

        uint32_t instanceCount = 1;
        uint32_t firstInstance = 0;
    };

    // Everything that one compute dispatch needs
    struct DispatchDesc
    {
        ComputePipeline* pipeline = nullptr;
        ResourceBindings bindings;
        PushConstants constants;

        // Each group runs as many threads as the shader's numthreads
        uint32_t groupCountX = 1;
        uint32_t groupCountY = 1;
        uint32_t groupCountZ = 1;
    };

    // Records GPU work. Nothing runs until you submit it to the device.
    // Keeps every resource it uses alive until the GPU finishes.
    class CommandList : public RefCounted
    {
    public:
        // Starts over, dropping anything recorded but not submitted
        virtual void Begin() = 0;
        virtual void End() = 0;

        // Also resets the viewport and scissor to cover the whole target
        virtual void BeginRendering(const RenderingDesc& desc) = 0;
        virtual void EndRendering() = 0;

        // Only between BeginRendering and EndRendering
        virtual void SetViewport(const Rect& viewport) = 0;
        virtual void SetScissor(const Rect& scissor) = 0;
        virtual void Draw(const DrawDesc& desc) = 0;

        // Only outside of BeginRendering and EndRendering
        virtual void Dispatch(const DispatchDesc& desc) = 0;
        virtual void CopyBuffer(Buffer* destination, uint64_t destinationOffset, Buffer* source, uint64_t sourceOffset,
                                uint64_t size) = 0;

        // These copy data right away, so you can free it afterwards. Commands recorded earlier still see the old contents.
        virtual void UploadBuffer(Buffer* buffer, std::span<const std::byte> data, uint64_t offset = 0) = 0;
        virtual void UploadTexture(Texture* texture, std::span<const std::byte> data, uint32_t mipLevel = 0) = 0;
    };
}