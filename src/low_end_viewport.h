#pragma once

#include "imgui.h"
#include "scene_model.h"
#include <vector>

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

// Draw actual scene mesh components in the lightweight CPU viewport.
void DrawNwrasSceneMeshPreview(ImDrawList* draw, const NwrasScene& scene,
    const ImVec2& center, float scale, float yawRadians, float pitchRadians,
    NwrasEntityId selectedEntity);

// Render scene meshes into a transparent CPU color buffer using per-pixel depth testing.
bool RenderNwrasSceneMeshPreview(const NwrasScene& scene, float yawRadians, float pitchRadians,
    float targetX, float targetY, float targetZ, float cameraDistance,
    NwrasEntityId selectedEntity, int width, int height, std::vector<ImU32>& pixels,
    std::vector<float>& depthBuffer);

// Pick the closest visible mesh under a pixel in the software viewport.
bool PickNwrasSceneMesh(const NwrasScene& scene, float yawRadians, float pitchRadians,
    float targetX, float targetY, float targetZ, float cameraDistance,
    int width, int height, float pixelX, float pixelY, NwrasEntityId& pickedEntity);
