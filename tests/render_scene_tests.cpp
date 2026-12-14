#include "render_scene.h"

#include <cassert>
#include <iostream>

int main() {
    {
        NwrasRenderScene scene;
        const auto result = ValidateNwrasRenderScene(scene);
        assert(result.valid);
    }
    {
        NwrasRenderScene scene;
        scene.camera.verticalFovDegrees = 180.0f;
        const auto result = ValidateNwrasRenderScene(scene);
        assert(!result.valid);
    }
    {
        NwrasRenderScene scene;
        scene.materials.push_back(NwrasMaterial{});
        NwrasMesh mesh;
        mesh.materialIndex = 0;
        mesh.vertices.resize(3);
        mesh.indices = {0, 1, 3};
        scene.meshes.push_back(mesh);
        const auto result = ValidateNwrasRenderScene(scene);
        assert(!result.valid);
    }
    {
        NwrasRenderScene scene;
        scene.materials.push_back(NwrasMaterial{});
        scene.materials[0].roughness = 2.0f;
        const auto result = ValidateNwrasRenderScene(scene);
        assert(!result.valid);
    }
    std::cout << "Render scene validation tests passed.\n";
    return 0;
}
