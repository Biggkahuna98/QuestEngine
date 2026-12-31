#include "ImGuiLayer.h"

#include <Quest/Core/Filesystem/File.h>
#include <Quest/Platform/ImGuiPlatform.h>

#include <algorithm>
#include <cstddef>
#include <span>

namespace Quest
{
    namespace
    {
        // Matches Constants in ImGui.slang
        struct Constants
        {
            ImVec2 displayPosition;
            ImVec2 displaySize;
        };

        // Makes a new buffer if the old one is too small. The GPU may still be using the old one,
        // but the command list that used it keeps it alive.
        bool Reserve(GraphicsDevice& device, Ref<Buffer>& buffer, const char* name, uint64_t size, BufferUsage usage)
        {
            if (!buffer || buffer->GetDesc().size < size)
                buffer = device.CreateBuffer({.debugName = name, .size = size + size / 2, .usage = usage});
            return static_cast<bool>(buffer);
        }
    }

    std::unique_ptr<ImGuiLayer> ImGuiLayer::Create(const Window& window, GraphicsDevice& device, Format targetFormat)
    {
        std::unique_ptr<ImGuiLayer> layer(new ImGuiLayer(device));

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::StyleColorsDark();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;
        io.BackendRendererName = "Quest RHI";
        io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset; // Allows more than 65536 vertices with 16-bit indices

        layer->m_PlatformReady = InitImGuiPlatform(window);
        if (!layer->m_PlatformReady || !layer->CreateResources(targetFormat))
            return nullptr;
        return layer;
    }

    ImGuiLayer::~ImGuiLayer()
    {
        if (m_PlatformReady)
            ShutdownImGuiPlatform();
        ImGui::DestroyContext();
    }

    void ImGuiLayer::BeginFrame()
    {
        BeginImGuiPlatformFrame();
        ImGui::NewFrame();
    }

    void ImGuiLayer::EndFrame()
    {
        // Only builds the lists of triangles. Nothing goes to the GPU yet.
        ImGui::Render();
    }

    void ImGuiLayer::Render(CommandList& commandList, Texture* target)
    {
        const ImDrawData* drawData = ImGui::GetDrawData();
        if (!drawData || drawData->TotalIdxCount == 0)
            return;

        // Copies aren't allowed while rendering, so do this first
        if (!UploadGeometry(commandList, *drawData))
            return;

        commandList.BeginRendering({.colorTargets = {{.texture = target, .loadOp = LoadOp::Load}}});

        const ImVec2 origin = drawData->DisplayPos;
        const ImVec2 scale = drawData->FramebufferScale;
        const auto targetWidth = static_cast<float>(target->GetDesc().width);
        const auto targetHeight = static_cast<float>(target->GetDesc().height);

        uint32_t firstIndex = 0;
        int32_t firstVertex = 0;
        for (const ImDrawList* drawList : drawData->CmdLists)
        {
            for (const ImDrawCmd& command : drawList->CmdBuffer)
            {
                if (command.UserCallback)
                {
                    if (command.UserCallback != ImDrawCallback_ResetRenderState)
                        command.UserCallback(drawList, &command);
                    continue;
                }

                // The clip rectangle can go past the edges of the window, but a scissor can't
                const float left = std::clamp((command.ClipRect.x - origin.x) * scale.x, 0.0f, targetWidth);
                const float top = std::clamp((command.ClipRect.y - origin.y) * scale.y, 0.0f, targetHeight);
                const float right = std::clamp((command.ClipRect.z - origin.x) * scale.x, 0.0f, targetWidth);
                const float bottom = std::clamp((command.ClipRect.w - origin.y) * scale.y, 0.0f, targetHeight);
                if (right <= left || bottom <= top)
                    continue;

                commandList.SetScissor({
                    .x = static_cast<int32_t>(left),
                    .y = static_cast<int32_t>(top),
                    .width = static_cast<uint32_t>(right - left),
                    .height = static_cast<uint32_t>(bottom - top),
                });
                commandList.Draw({
                    .pipeline = m_Pipeline.Get(),
                    .vertexBuffers = {m_VertexBuffer.Get()},
                    .bindings = {command.GetTexID(), m_Sampler.Get()},
                    .constants = Constants{origin, drawData->DisplaySize},
                    .indexBuffer = m_IndexBuffer.Get(),
                    .indexFormat = IndexFormat::Uint16,
                    .count = command.ElemCount,
                    .first = firstIndex + command.IdxOffset,
                    .vertexOffset = firstVertex + static_cast<int32_t>(command.VtxOffset),
                });
            }
            firstIndex += static_cast<uint32_t>(drawList->IdxBuffer.Size);
            firstVertex += drawList->VtxBuffer.Size;
        }

        commandList.EndRendering();
    }

    bool ImGuiLayer::CreateResources(Format targetFormat)
    {
        const auto shader = ReadBinaryFile(QUEST_SHADER_CACHE_DIRECTORY "/ImGui.spv");
        if (!shader)
            return false;

        static_assert(sizeof(ImDrawIdx) == 2, "Render uses IndexFormat::Uint16");
        m_Pipeline = m_Device.CreateGraphicsPipeline({
            .debugName = "ImGui",
            .shaderCode = *shader,
            .bindings = {BindingType::Texture, BindingType::Sampler},
            .vertexBuffers = {{.stride = sizeof(ImDrawVert)}},
            .vertexAttributes = {
                {.format = Format::RG32Float, .offset = offsetof(ImDrawVert, pos)},
                {.format = Format::RG32Float, .offset = offsetof(ImDrawVert, uv)},
                {.format = Format::RGBA8Unorm, .offset = offsetof(ImDrawVert, col)},
            },
            .colorFormats = {targetFormat},
            .blendMode = BlendMode::Alpha,
        });
        m_Sampler = m_Device.CreateSampler({.debugName = "ImGui", .addressMode = AddressMode::ClampToEdge});

        ImFontAtlas& fonts = *ImGui::GetIO().Fonts;
        unsigned char* pixels = nullptr;
        int width = 0;
        int height = 0;
        fonts.GetTexDataAsRGBA32(&pixels, &width, &height);

        const size_t size = static_cast<size_t>(width) * static_cast<size_t>(height) * 4;
        m_FontTexture = m_Device.CreateTexture({
            .debugName = "ImGui Font",
            .width = static_cast<uint32_t>(width),
            .height = static_cast<uint32_t>(height),
            .format = Format::RGBA8Unorm,
        }, std::as_bytes(std::span(pixels, size)));
        fonts.SetTexID(m_FontTexture.Get());

        return m_Pipeline && m_Sampler && m_FontTexture;
    }

    bool ImGuiLayer::UploadGeometry(CommandList& commandList, const ImDrawData& drawData)
    {
        m_Vertices.clear();
        m_Indices.clear();
        for (const ImDrawList* drawList : drawData.CmdLists)
        {
            m_Vertices.insert(m_Vertices.end(), drawList->VtxBuffer.begin(), drawList->VtxBuffer.end());
            m_Indices.insert(m_Indices.end(), drawList->IdxBuffer.begin(), drawList->IdxBuffer.end());
        }

        const auto vertices = std::as_bytes(std::span(m_Vertices));
        const auto indices = std::as_bytes(std::span(m_Indices));
        if (!Reserve(m_Device, m_VertexBuffer, "ImGui Vertices", vertices.size(), BufferUsage::Vertex) ||
            !Reserve(m_Device, m_IndexBuffer, "ImGui Indices", indices.size(), BufferUsage::Index))
            return false;

        commandList.UploadBuffer(m_VertexBuffer.Get(), vertices);
        commandList.UploadBuffer(m_IndexBuffer.Get(), indices);
        return true;
    }
}
