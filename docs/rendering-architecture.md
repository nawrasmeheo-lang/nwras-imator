# NWras Imator Rendering Architecture

## Goal

Use one application-owned scene snapshot with multiple interchangeable rendering
backends. The real-time viewport and final-quality renderer are separate roles,
but both consume the same scene model.

## Current implementation

- `NwrasRenderScene` defines engine-independent objects, transforms, indexed
  meshes, PBR-style materials, cameras, lights, and environment color.
- `INwrasRenderBackend` defines initialization, target resize, rendering, and
  shutdown lifecycle.
- `NwrasRenderBackendRegistry` currently lists the legacy UI preview and the
  planned Filament and Cycles integrations.
- Filament and Cycles are not linked or executable yet. The current viewport is
  still an ImGui/OpenGL UI preview, not a 3D scene renderer.

## Integration sequence

1. Implement the application scene/document model and produce immutable
   `NwrasRenderScene` snapshots.
2. Implement a Filament backend for the viewport. It owns the Filament Engine,
   Renderer, SwapChain, View, Scene, camera, materials, and GPU resource cache.
3. Add stable object/material identifiers and incremental scene updates so
   editing does not rebuild all GPU resources every frame.
4. Implement the Cycles backend for final rendering, translating the same
   snapshot into Cycles geometry, shader, camera, and light data.
5. Add render jobs, cancellation, progress reporting, and output management.

## Rules

- Do not expose Filament or Cycles types in editor-facing scene data.
- A backend must report unavailable until its SDK is found and initialization
  succeeds.
- Never silently fall back from final path tracing to the viewport preview.
- Keep renderer-specific settings in backend-owned settings structures; shared
  output dimensions and file paths belong to render options.
