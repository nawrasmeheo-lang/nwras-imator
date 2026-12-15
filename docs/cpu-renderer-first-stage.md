# NWras CPU Renderer (first stage)

NWras includes a built-in CPU triangle renderer intended to provide a rendering path on legacy GPUs and systems without Vulkan or GPU compute.

## Current features

- Transforms triangle meshes into a renderable scene snapshot.
- Perspective camera rays with configurable output dimensions.
- Material base color, roughness and metallic data are accepted.
- Directional and point-light direct illumination.
- Optional hard shadow rays.
- A simple diffuse ambient/bounce approximation.
- Configurable samples per pixel and bounded output dimensions.
- RGBA8 output buffer and ray counter.

## API

Include `cpu_renderer.h`, create `NwrasCpuRenderer`, and call `Render(scene, settings, result)`. The renderer is independent of OpenGL and can run on CPU-only systems.

## Important limitations

This first implementation is a basic CPU ray/triangle renderer, not Blender Cycles and not a physically complete path tracer. Its bounce term is an approximation, samples currently use a deterministic subpixel pattern, and it does not yet implement BVH acceleration, indirect multi-bounce transport, physically based BRDFs, image textures, transparency, motion blur, denoising, or a render queue. The editor's Render Image command and final-image display are not connected yet; the renderer core is compiled and has its own CTest target.

The real-time viewport remains the existing low-end CPU raster preview. A true GPU real-time renderer (Eevee-like) is a separate next stage and must be validated against the target Intel HD 4000/OpenGL driver rather than requiring Vulkan.
