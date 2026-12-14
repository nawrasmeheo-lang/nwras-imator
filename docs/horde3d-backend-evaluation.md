# Horde3D Backend Evaluation

## Decision

Horde3D is the first viewport-renderer candidate to evaluate for NWras. It is
not yet integrated, and it must not be reported as an available renderer until
a real backend initializes and renders the NWras scene.

The evaluation is pinned to the upstream Horde3D 2.1.0 code line. Before
shipping, record the exact upstream commit SHA used by the build and preserve
the corresponding license and notices.

## Why it is the first candidate

The upstream project documents a desktop OpenGL 2 renderer backend and an
OpenGL 4 backend. The OpenGL 2 backend can be explicitly selected, which is
the compatibility path to investigate for the Intel HD Graphics 4000 target.
The project also provides scene nodes, materials, textures, shader pipelines,
shadow maps, particles, skeletal animation, morph targets, and common image
formats.

Upstream sources:
- https://github.com/horde3d/Horde3D
- https://horde3d.org/docs/html/_faq.html
- https://horde3d.org/docs/html/_api.html

## Important compatibility distinction

Horde3D's FAQ distinguishes its minimum OpenGL 2.0 path from its newer
OpenGL 3.3 renderer backend. NWras must explicitly build and select the
OpenGL 2 backend for the initial compatibility experiment; it must not enable
the OpenGL 4 backend by default.

OpenGL 2 support is a minimum API requirement, not a guarantee of acceptable
performance or availability of every advanced effect on Intel HD 4000. Effects
such as tessellation and compute shaders require OpenGL 4.3 and are out of
scope for the low-end profile.

## Build requirements from upstream

- C++14 compiler (NWras already uses C++17).
- CMake 3.14 or newer (NWras requires 3.20).
- Desktop OpenGL for the GL2 backend.
- GLFW or SDL only when Horde3D examples are built; NWras should disable
  upstream examples and use its existing GLFW window.
- Qt and Lua are only needed if the separate Horde3D editor is enabled; NWras
  should keep that editor disabled.

## Integration plan

1. Build Horde3D with GL2 enabled, GL4 disabled, examples/tests/editor disabled.
2. Run a standalone smoke test using NWras's existing GLFW-created OpenGL
   context and verify clean initialization/shutdown.
3. Render a known triangle/cube and a small texture before writing the scene
   bridge.
4. Translate NWras meshes, transforms, camera, lights, and materials into
   Horde3D resources and scene nodes.
5. Add explicit low-memory defaults for shadow-map size, texture filtering,
   and render target dimensions.
6. Compare the result with the existing CPU preview and test on the actual
   Intel HD 4000 machine.

## Acceptance criteria

- Builds on Windows 10 x64 without requiring Vulkan.
- Uses the GL2 backend for the compatibility profile.
- Initializes against the OpenGL context owned by NWras without creating a
  conflicting window/context.
- Draws geometry and samples a texture.
- Shuts down without leaking renderer resources.
- Does not break the existing CPU preview or CI builds when Horde3D is absent.

## Current status

Evaluation documented; no Horde3D source is vendored or linked yet. The
registry entry intentionally remains unavailable until the smoke test and
scene bridge are implemented. OGRE 1.x remains the fallback candidate.
