#include "render_backend.h"

NwrasRenderBackendRegistry::NwrasRenderBackendRegistry() {
    // This is the existing editor-side OpenGL/ImGui preview, not yet a full
    // scene renderer. Keep its status explicit so the UI never over-promises.
    backends_.push_back({
        "legacy-opengl-preview", "Legacy OpenGL UI Preview", "Viewport",
        "Available (UI preview only)",
        "Current OpenGL/ImGui workspace preview. It does not render scene geometry yet.",
        true
    });
    backends_.push_back({
        "horde3d", "Horde3D (OpenGL 2 compatibility candidate)", "Viewport",
        "Evaluation candidate (not integrated)",
        "First renderer candidate for the Intel HD 4000 target. The GL2 backend, context sharing, and NWras scene bridge must pass validation before this backend becomes available.",
        false
    });
    backends_.push_back({
        "filament", "Google Filament", "Viewport",
        "Not integrated",
        "Planned real-time PBR backend. Requires a dedicated native-window render surface and scene bridge.",
        false
    });
    backends_.push_back({
        "nwras-cpu-path-tracer", "NWras CPU Path Tracer", "Final",
        "Available (early CPU renderer)",
        "Built-in CPU triangle renderer with direct lighting, hard shadows, and a simple diffuse bounce approximation. Designed for systems without modern GPU compute; not yet a full unbiased path tracer.",
        true
    });
    backends_.push_back({
        "cycles", "Blender Cycles", "Final",
        "Not integrated",
        "External Cycles integration is not included. NWras has its own independent CPU renderer.",
        false
    });
}

const NwrasRenderBackendInfo* NwrasRenderBackendRegistry::Find(const std::string& id) const {
    for (const auto& backend : backends_)
        if (backend.id == id) return &backend;
    return nullptr;
}

bool NwrasRenderBackendRegistry::SetViewportBackend(const std::string& id) {
    lastError_.clear();
    const auto* backend = Find(id);
    if (!backend || !backend->available || (backend->role != "Viewport" && backend->role != "Both")) {
        lastError_ = "Selected viewport renderer is not available.";
        return false;
    }
    viewportBackend_ = id;
    return true;
}

bool NwrasRenderBackendRegistry::SetFinalBackend(const std::string& id) {
    lastError_.clear();
    const auto* backend = Find(id);
    if (!backend || !backend->available || (backend->role != "Final" && backend->role != "Both")) {
        lastError_ = "Selected final renderer is not available.";
        return false;
    }
    finalBackend_ = id;
    return true;
}
