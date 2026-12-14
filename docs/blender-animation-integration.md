# Blender Animation Integration

## Decision

NWras will use Blender's animation system as the animation authority. NWras will
not implement a replacement keyframe, curve, rig, or NLA engine from scratch.

The target capabilities are Blender Actions, F-Curves, NLA tracks/strips,
armatures and pose evaluation, constraints, and drivers. The exact API surface
must be pinned to one Blender release before implementation.

## Important integration and licensing constraint

Blender is not currently an embeddable animation SDK. Its animation data and
evaluation are part of Blender's application architecture and depend on
Blender's ID/RNA/dependency-graph and other core systems. Linking a small
standalone "animation library" from the source tree must not be assumed to work.

Blender's official licensing information states that Blender is GPL software.
The Blender FAQ distinguishes software that runs outside Blender and exchanges
data from software that uses Blender source/API; executing Blender to read and
operate on data is described as a way to keep the surrounding application
under its own license. If NWras links Blender code or incorporates its API
directly, distribution and source-availability obligations need a deliberate
GPL compliance review. This document is an engineering note, not legal advice.

References:
- https://www.blender.org/about/license/
- https://www.blender.org/support/faq/
- https://developer.blender.org/docs/license/
- https://docs.blender.org/api/5.2/bpy.types.Action.html
- https://docs.blender.org/api/dev/bpy.types.FCurve.html

## Integration options to validate

### A. In-process Blender core integration (requested target)

Investigate whether a maintainable, supported subset of Blender can be built
and linked into NWras while retaining the existing GLFW/OpenGL application
context. This is a high-risk research task, not an assumed capability.

Before implementation:
1. Pin an exact Blender release and source commit.
2. Map the minimum source modules and runtime initialization required for
   Actions, F-Curves, armatures, constraints, drivers, and dependency-graph
   evaluation.
3. Determine whether those modules can be built as reusable libraries without
   starting Blender's window manager or taking ownership of the graphics
   context.
4. Build a separate minimal proof-of-concept before changing the NWras app.
5. Document the GPL consequences for NWras distribution and provide the
   required corresponding source if this route is shipped.

### B. Blender worker process (fallback)

If in-process extraction proves impractical, run the official Blender executable
as a separate worker process. NWras can exchange project/animation data with
it through documented files or a versioned IPC protocol, then consume evaluated
transforms and animation data. This is not the same as embedding Blender's
animation engine in-process, so it is a fallback rather than the requested
end state.

## NWras boundary

Keep NWras scene IDs, editor UI, Outliner, and viewport independent of Blender
types. Add an adapter boundary only after the proof-of-concept establishes the
actual integration surface. Do not expose Blender C/C++ structs in editor-facing
scene data.

## Acceptance criteria

- Real Blender Action and F-Curve evaluation is demonstrated, not a mock.
- Armature pose evaluation is demonstrated for a skinned character.
- NLA blending and constraints are tested before claiming support.
- Evaluation works without creating a second window or conflicting OpenGL
  context if the in-process route is selected.
- Windows 10 x64 is tested; low-memory behavior is measured on the target
  Intel HD 4000 / 4 GB machine rather than inferred.
- License notices and corresponding-source obligations are documented.
- Existing NWras scene and CPU preview continue to build and run.

## Current status

Architecture decision recorded. No Blender source is vendored, linked, or
executed by NWras yet. No Blender animation feature is currently implemented.
The next engineering milestone is a standalone feasibility proof-of-concept,
not a user-facing animation timeline.
