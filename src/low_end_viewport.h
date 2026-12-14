#pragma once

#include "imgui.h"

// Lightweight CPU-projected solid preview for legacy GPUs.
// This is a viewport fallback/demo primitive, not a replacement for a full
// scene renderer. It deliberately uses ImDrawList so it works with the
// application's existing OpenGL 3.0 context and does not require Vulkan.
void DrawNwrasLowEndCubePreview(
    ImDrawList* draw,
    const ImVec2& center,
    float size,
    float yawRadians,
    float pitchRadians);
