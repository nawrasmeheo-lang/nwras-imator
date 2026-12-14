# Low-end viewport compatibility

## Target test machine

The first compatibility target is Windows 10 64-bit with an Intel Core i3-3217U,
Intel HD Graphics 4000, and 4 GB RAM.

## Rendering constraints

- Keep the application context on the existing GLFW/OpenGL path.
- Do not require Vulkan or a modern discrete GPU to launch the editor.
- Keep the Dear ImGui interface renderer independent from optional scene-renderer SDKs.
- Prefer small batches, modest viewport resolution, low-cost shading, and optional overlays.
- Treat Filament and Cycles as optional integrations; neither is required by the low-end path.

## Current implementation milestone

`src/low_end_viewport.cpp` provides a CPU-projected sample cube drawn through
Dear ImGui's existing draw list. It has a small orbit interaction using middle
mouse drag and is intended to verify a legacy-GPU-friendly viewport presentation
path without adding a graphics SDK or raising the OpenGL context requirement.

This is **not yet a general 3D scene renderer**: it does not consume
`NwrasRenderScene`, render arbitrary meshes, perform depth-buffered rasterization,
or provide materials, lights, picking, or transform tools. The existing scene
snapshot and backend interfaces remain the foundation for those next steps.

## Next implementation steps

1. Connect viewport camera state and mesh data to the shared scene snapshot.
2. Add a small OpenGL 3.x raster backend with a conservative shader path and
   explicit capability checks; retain a CPU/ImGui fallback for unsupported drivers.
3. Add adaptive quality controls for viewport scale, overlays, shadows, and
   texture budgets.
4. Test on the HD Graphics 4000 machine before enabling higher-cost paths by default.
5. Only advertise a backend as available after initialization and a real scene
   render have both succeeded.
