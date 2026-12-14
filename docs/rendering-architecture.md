# NWras Imator Rendering Architecture

## Goal

Use one application-owned scene snapshot with interchangeable rendering
backends. The real-time viewport and final-quality renderer are separate roles,
but both consume the same scene model.

## Current implementation

- `NwrasRenderScene` defines engine-independent objects, transforms, indexed
  meshes, PBR-style material data, cameras, lights, and environment color.
- `INwrasRenderBackend` defines initialization, target resize, rendering, and
  shutdown lifecycle.
- `NwrasRenderBackendRegistry` lists the legacy UI preview, Horde3D as the
  first compatibility candidate, and the planned Filament and Cycles options.
- No third-party scene renderer is integrated yet. The current scene viewport
  remains the CPU software preview; the legacy OpenGL entry is UI preview only.

## Viewport renderer selection

Horde3D is the first candidate being evaluated because upstream provides a
desktop OpenGL 2 renderer backend. The compatibility experiment must explicitly
enable GL2 and disable GL4, examples, tests, and the separate Qt editor.

Horde3D is not marked available until all of the following work:
- Build the pinned upstream source.
- Initialize it using the OpenGL context already owned by NWras.
- Render test geometry and a texture.
- Translate the NWras scene, transforms, camera, lights, and materials.
- Verify clean resource shutdown and test on Intel HD Graphics 4000.

See `docs/horde3d-backend-evaluation.md` for requirements and acceptance
criteria. OGRE 1.x remains the fallback candidate if the Horde3D experiment
fails.

## Final renderer

Cycles remains a future final-rendering option. It is not linked or executable.
Scene/material translation, render jobs, cancellation, progress, and output
management are still required.

## Rules

- Do not expose third-party renderer types in editor-facing scene data.
- A backend must report unavailable until its SDK is found and initialization
  succeeds.
- Never silently fall back from final rendering to the viewport preview.
- Keep renderer-specific settings in backend-owned settings structures; shared
  output dimensions and file paths belong to render options.
- Preserve the existing CPU preview as a low-end fallback during integration.
