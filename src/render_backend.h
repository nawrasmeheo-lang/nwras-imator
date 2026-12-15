#pragma once

#include "render_pipeline.h"

#include <string>
#include <vector>

// Renderer discovery is deliberately separate from the editor UI. Concrete
// engines can be added without making the viewport depend on a specific SDK.
enum class NwrasRenderRole { Viewport, Final, Both };

struct NwrasRenderBackendInfo {
    std::string id;
    std::string name;
    std::string role;
    std::string status;
    std::string description;
    bool available = false;
};

class NwrasRenderBackendRegistry {
public:
    NwrasRenderBackendRegistry();

    const std::vector<NwrasRenderBackendInfo>& Backends() const { return backends_; }
    const NwrasRenderBackendInfo* Find(const std::string& id) const;
    bool SetViewportBackend(const std::string& id);
    bool SetFinalBackend(const std::string& id);
    const std::string& ViewportBackend() const { return viewportBackend_; }
    const std::string& FinalBackend() const { return finalBackend_; }
    const std::string& LastError() const { return lastError_; }

private:
    std::vector<NwrasRenderBackendInfo> backends_;
    std::string viewportBackend_ = "legacy-opengl-preview";
    std::string finalBackend_ = "nwras-cpu-path-tracer";
    std::string lastError_;
};
