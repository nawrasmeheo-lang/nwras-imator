# Nwras Animator Engine Core — Phase 1

## Purpose

Phase 1 establishes a small, renderer-independent C++ runtime foundation. It is designed to coexist with the current GLFW + Dear ImGui editor and the low-end CPU-projected viewport sample.

## Included

- Stable, non-zero entity IDs within a scene lifetime.
- Scene graph nodes with names, parent relationships, enabled state and local transforms.
- Quaternion rotations and column-major 4x4 transform matrices.
- Parent/child world-matrix composition.
- Cycle-safe reparenting and recursive subtree deletion.
- A bounded fixed-step clock with interpolation alpha and dropped-time reporting.
- Unit tests registered through CTest.

## Compatibility decisions

- C++17; no new third-party dependencies.
- No Vulkan requirement and no mandatory renderer SDK.
- The core does not create an OpenGL context or own editor UI state.
- Existing render-scene and backend interfaces remain separate until the next integration step.

## Deliberate limits

This phase is not yet a complete scene/component framework. It does not implement mesh components, animation graphs, physics, asset import, serialization, undo/redo, GPU rendering, or final rendering. World transforms are calculated on request rather than cached; this keeps the first implementation simple and predictable.

## Build and test

Configure and build as usual, then run:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Next phase

Connect scene nodes to editor selection and Outliner, add typed components (mesh, camera, light), and define serialization before integrating an external renderer.
