#include "cpu_renderer.h"
#include <cassert>
#include <iostream>

int main(){
    NwrasRenderScene scene;
    NwrasMaterial material;material.baseColor={0.8f,0.25f,0.1f,1};scene.materials.push_back(material);
    NwrasMesh mesh;mesh.materialIndex=0;
    mesh.vertices={{{-1,-1,0},{0,0,1},{0,0}},{{1,-1,0},{0,0,1},{1,0}},{{0,1,0},{0,0,1},{0.5f,1}}};
    mesh.indices={0,1,2};scene.meshes.push_back(mesh);
    NwrasSceneObject object;object.meshIndex=0;scene.objects.push_back(object);
    scene.camera.position={0,0,4};scene.camera.target={0,0,0};
    NwrasLight light;light.type=NwrasLightType::Directional;light.direction={0,0,-1};light.intensity=900;scene.lights.push_back(light);
    NwrasCpuRenderer renderer;NwrasCpuRenderResult result;
    NwrasCpuRenderSettings settings;settings.width=64;settings.height=64;settings.samplesPerPixel=2;
    assert(renderer.Render(scene,settings,result));assert(result.success);assert(result.rgba.size()==64u*64u*4u);assert(result.raysCast==64u*64u*2u);
    settings.width=0;assert(!renderer.Render(scene,settings,result));
    std::cout<<"CPU renderer tests passed\n";
}
