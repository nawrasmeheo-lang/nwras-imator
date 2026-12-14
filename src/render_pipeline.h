#pragma once

#include "render_scene.h"

#include <cstdint>
#include <string>

enum class NwrasRenderPass { Viewport, Final };
enum class NwrasRenderStatus { Success, NotReady, InvalidScene, DeviceError, Cancelled };

struct NwrasRenderTarget {
    void* nativeWindow = nullptr;
    std::uint32_t width = 1;
    std::uint32_t height = 1;
    std::uint32_t samples = 1;
};

struct NwrasRenderOptions {
    std::uint32_t width = 1920;
    std::uint32_t height = 1080;
    std::uint32_t samples = 64;
    bool denoising = true;
    bool transparentBackground = false;
    std::string outputPath;
    std::string outputFormat = "png";
};

struct NwrasRenderResult {
    NwrasRenderStatus status = NwrasRenderStatus::NotReady;
    std::string message;
    std::string outputPath;
    double elapsedSeconds = 0.0;
};

// Every renderer consumes the same engine-independent scene snapshot.
// Implementations must own and release their engine-specific resources.
class INwrasRenderBackend {
public:
    virtual ~INwrasRenderBackend() = default;
    virtual const char* Id() const = 0;
    virtual bool Initialize(std::string& error) = 0;
    virtual bool Resize(const NwrasRenderTarget& target, std::string& error) = 0;
    virtual NwrasRenderResult Render(
        NwrasRenderPass pass,
        const NwrasRenderScene& scene,
        const NwrasRenderOptions& options) = 0;
    virtual void Shutdown() = 0;
};
