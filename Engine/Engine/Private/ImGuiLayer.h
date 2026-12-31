#pragma once

#include <Quest/RHI/GraphicsDevice.h>

#include <imgui.h>

#include <memory>
#include <vector>

namespace Quest
{
    class Window;

    // Owns the ImGui context, and draws it with the RHI
    class ImGuiLayer
    {
    public:
        // Returns nullptr on failure
        static std::unique_ptr<ImGuiLayer> Create(const Window& window, GraphicsDevice& device, Format targetFormat);
        ~ImGuiLayer();

        ImGuiLayer(const ImGuiLayer&) = delete;
        ImGuiLayer& operator=(const ImGuiLayer&) = delete;

        // ImGui calls are only allowed between these two
        void BeginFrame();
        void EndFrame();

        // Draws the last frame on top of the target. Call outside of BeginRendering and EndRendering.
        void Render(CommandList& commandList, Texture* target);

    private:
        explicit ImGuiLayer(GraphicsDevice& device) : m_Device(device) {}

        bool CreateResources(Format targetFormat);
        bool UploadGeometry(CommandList& commandList, const ImDrawData& drawData);

        GraphicsDevice& m_Device;
        bool m_PlatformReady = false;

        Ref<GraphicsPipeline> m_Pipeline;
        Ref<Texture> m_FontTexture;
        Ref<Sampler> m_Sampler;

        // Every draw list, one after another
        std::vector<ImDrawVert> m_Vertices;
        std::vector<ImDrawIdx> m_Indices;
        Ref<Buffer> m_VertexBuffer;
        Ref<Buffer> m_IndexBuffer;
    };
}
