#pragma once

#include "render_scene.h"
#include <cstdint>
#include <vector>

struct NwrasCpuRenderSettings {
    int width = 320;
    int height = 180;
    int samplesPerPixel = 1;
    int maxBounces = 2;
    float ambientStrength = 0.08f;
    bool shadows = true;
};

struct NwrasCpuRenderResult {
    bool success = false;
    std::string error;
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> rgba;
    std::uint64_t raysCast = 0;
};

// CPU renderer for low-end and legacy-GPU systems. Triangle geometry, direct
// lighting, hard shadows, diffuse bounce approximation, and progressive samples.
class NwrasCpuRenderer {
public:
    bool Render(const NwrasRenderScene& scene,
                const NwrasCpuRenderSettings& settings,
                NwrasCpuRenderResult& result) const;
};
