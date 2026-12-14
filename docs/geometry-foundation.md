# Nwras Animator — Geometry Foundation

This module adds dependency-free CPU mesh generation for the first real scene geometry pipeline.

## Primitives
- Cube: face-separated vertices, per-face normals and UVs.
- Plane: configurable dimensions and subdivisions.
- UV sphere: configurable rings and segments, smooth normals and UV seam.

## Data contract
Each vertex contains position, normal and UV coordinates. Indices are 32-bit and grouped as counter-clockwise triangles. Every generated mesh includes an axis-aligned bounding box and is validated for finite attributes and in-range triangle indices.

## Limits
This is geometry generation, not GPU rendering. Mesh upload, material binding, depth testing, camera projection, picking and lighting remain separate renderer/editor tasks. Primitive tessellation limits protect memory on low-end systems.
