# Low-end viewport compatibility

## Target test machine

The first compatibility target is Windows 10 64-bit with an Intel Core i3-3217U,
Intel HD Graphics 4000, and 4 GB RAM.

## Rendering constraints

- Keep the application context on the existing GLFW/OpenGL path.
- Do not require Vulkan or a modern discrete GPU to launch the editor.
- Keep optional scene-renderer SDKs out of the low-end path.
- Prefer a bounded software framebuffer, low-cost flat shading, and optional overlays.
- Treat Filament and Cycles as optional integrations; neither is required by this path.

## Current viewport implementation

The viewport now consumes the actual mesh components in `NwrasScene`:

- Reads enabled scene nodes, mesh renderer visibility, mesh assets, and world transforms.
- Uses an explicit orbit camera target, yaw/pitch, and bounded camera distance.
- Supports middle-mouse orbit, Shift+middle-mouse pan, mouse-wheel zoom, and Home to reset the view.
- Applies perspective projection relative to the orbit camera target.
- Clips triangles against a near plane before perspective division.
- Rasterizes triangles into a bounded CPU color buffer.
- Uses a per-pixel depth buffer so nearer surfaces win independently of triangle submission order.
- Uploads the small software-rendered image as an OpenGL texture and displays it in Dear ImGui.
- Highlights the selected mesh with the current selection tint.
- Supports CPU ray/triangle object picking from a left click in the viewport, using the same orbit camera and perspective projection as the rasterizer.
- Provides axis handles for Move, Rotate, and Scale. Select an object, press G/R/S, then drag an X/Y/Z handle; Escape returns to Select.
- Keeps the CPU color and depth buffers between frames and resizes/fills them only when needed; triangle clipping uses fixed-size stack storage instead of per-triangle vectors.
- Supports material base colors and perspective-correct UV sampling of RGBA8 textures in the CPU rasterizer; P3/P6 PPM textures can be imported from the Properties panel.
- Supports a bounded transform undo/redo history for viewport Move/Rotate/Scale operations.

The raster target is capped at 480 pixels on its long side (with a minimum short side
of 180 pixels). This is a deliberately conservative first pass for older integrated
graphics and CPUs; it is not a measured performance guarantee for the target laptop.

## Known limitations

This is a **software solid-preview rasterizer**, not yet a complete production 3D
renderer. It currently has flat per-triangle shading and a simple fixed camera/light.
It does not yet implement normal mapping, mipmaps, anisotropic filtering, alpha blending,
shadows, physically based lighting, camera-component navigation, or animation evaluation. Transform history currently covers viewport Move/Rotate/Scale edits only (up to 128 commands); it is not yet a general application-wide undo system. The viewport texture is still uploaded each frame; texture upload bandwidth and rasterizer profiling remain optimization opportunities.

Filament and Cycles remain unintegrated. Render Image and Render Animation are not
implemented by this viewport milestone.

## Next engineering steps

1. Add independent rasterizer tests for depth occlusion, near-plane clipping, and
   projection edge cases.
2. Add rasterizer unit tests for depth occlusion, near-plane clipping, and projection edge cases.
3. Reduce texture upload cost and profile rasterization on the HD Graphics 4000 target.
4. Add normal maps, mipmaps, alpha handling, and a more complete low-cost lighting model.
5. Benchmark on the HD Graphics 4000 target before making performance claims or
   raising the default quality budget.
6. Integrate a full renderer only after its initialization and real scene-render
   path are validated on the target hardware.
