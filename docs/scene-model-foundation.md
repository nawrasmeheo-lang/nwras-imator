# Scene Model Foundation

This layer connects the renderer-independent scene graph to generated mesh assets and basic scene components.

- NwrasScene owns the scene graph, mesh assets, mesh-renderer components, cameras and lights.
- Primitive entity creation supports Cube, Plane and UV Sphere.
- Meshes are validated before attachment. Mesh assets are currently copied per attachment; shared-asset instancing is a future optimization.
- Entity destruction removes descendant components and releases unreferenced mesh data.
- Camera parameters and light values receive basic finite/range validation.
- This is a data/model layer only. It does not upload GPU buffers, draw geometry, serialize projects, or provide a production renderer.
