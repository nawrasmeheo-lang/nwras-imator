#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

// Engine-independent scene snapshot. Backends translate this stable data model
// into their own GPU resources and acceleration structures.
struct NwrasVec2 { float x = 0.0f, y = 0.0f; };
struct NwrasVec3 { float x = 0.0f, y = 0.0f, z = 0.0f; };
struct NwrasVec4 { float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f; };

struct NwrasVertex {
    NwrasVec3 position;
    NwrasVec3 normal;
    NwrasVec2 uv;
};

struct NwrasMaterial {
    std::string name = "Default";
    NwrasVec4 baseColor{0.8f, 0.8f, 0.8f, 1.0f};
    float metallic = 0.0f;
    float roughness = 0.5f;
    float emissive = 0.0f;
};

struct NwrasMesh {
    std::string name;
    std::vector<NwrasVertex> vertices;
    std::vector<std::uint32_t> indices;
    std::uint32_t materialIndex = 0;
};

struct NwrasTransform {
    NwrasVec3 position;
    NwrasVec3 rotationEuler;
    NwrasVec3 scale{1.0f, 1.0f, 1.0f};
};

struct NwrasCamera {
    NwrasVec3 position{4.0f, 3.0f, 6.0f};
    NwrasVec3 target{0.0f, 0.0f, 0.0f};
    NwrasVec3 up{0.0f, 1.0f, 0.0f};
    float verticalFovDegrees = 50.0f;
    float nearPlane = 0.1f;
    float farPlane = 1000.0f;
};

enum class NwrasLightType { Directional, Point, Spot, Area };

struct NwrasLight {
    std::string name;
    NwrasLightType type = NwrasLightType::Point;
    NwrasVec3 position;
    NwrasVec3 direction{0.0f, -1.0f, 0.0f};
    NwrasVec3 color{1.0f, 1.0f, 1.0f};
    float intensity = 1000.0f;
    float range = 10.0f;
};

struct NwrasSceneObject {
    std::string name;
    NwrasTransform transform;
    std::uint32_t meshIndex = 0;
    bool visible = true;
};

struct NwrasRenderScene {
    std::string name = "Untitled Scene";
    std::vector<NwrasSceneObject> objects;
    std::vector<NwrasMesh> meshes;
    std::vector<NwrasMaterial> materials;
    std::vector<NwrasLight> lights;
    NwrasCamera camera;
    NwrasVec4 environmentColor{0.05f, 0.05f, 0.05f, 1.0f};
};

struct NwrasSceneValidation {
    bool valid = true;
    std::string error;
};

NwrasSceneValidation ValidateNwrasRenderScene(const NwrasRenderScene& scene);
