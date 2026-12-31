#pragma once

// imgui.h includes this before anything else

#include <Quest/ImGui/Export.h>

namespace Quest
{
    class Texture;
}

#define IMGUI_API QUEST_IMGUI_EXPORT

// Each backend is only used inside the module that compiles it
#define IMGUI_IMPL_API

// Lets you pass a texture straight to ImGui::Image
#define ImTextureID Quest::Texture*