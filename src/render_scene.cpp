#include "render_scene.h"

#include <cmath>
#include <sstream>

namespace {
bool IsFinite(float value) { return std::isfinite(value); }

bool IsFinite(const NwrasVec3& value) {
    return IsFinite(value.x) && IsFinite(value.y) && IsFinite(value.z);
}

bool IsFinite(const NwrasVec4& value) {
    return IsFinite(value.x) && IsFinite(value.y) && IsFinite(value.z) && IsFinite(value.w);
}
}

NwrasSceneValidation ValidateNwrasRenderScene(const NwrasRenderScene& scene) {
    NwrasSceneValidation result;
    if (scene.materials.empty() && !scene.meshes.empty()) {
        result.valid = false;
        result.error = "Scene meshes require at least one material.";
        return result;
    }

    for (std::size_t meshIndex = 0; meshIndex < scene.meshes.size(); ++meshIndex) {
        const auto& mesh = scene.meshes[meshIndex];
        if (mesh.materialIndex >= scene.materials.size()) {
            result.valid = false;
            result.error = "Mesh " + std::to_string(meshIndex) + " references a missing material.";
            return result;
        }
        if (mesh.indices.size() % 3 != 0) {
            result.valid = false;
            result.error = "Mesh " + std::to_string(meshIndex) + " index count is not a triangle list.";
            return result;
        }
        for (std::uint32_t index : mesh.indices) {
            if (index >= mesh.vertices.size()) {
                result.valid = false;
                result.error = "Mesh " + std::to_string(meshIndex) + " contains an out-of-range vertex index.";
                return result;
            }
        }
        for (const auto& vertex : mesh.vertices) {
            if (!IsFinite(vertex.position) || !IsFinite(vertex.normal) ||
                !IsFinite(vertex.uv.x) || !IsFinite(vertex.uv.y)) {
                result.valid = false;
                result.error = "Mesh " + std::to_string(meshIndex) + " contains non-finite vertex data.";
                return result;
            }
        }
    }

    for (std::size_t objectIndex = 0; objectIndex < scene.objects.size(); ++objectIndex) {
        const auto& object = scene.objects[objectIndex];
        if (!scene.meshes.empty() && object.meshIndex >= scene.meshes.size()) {
            result.valid = false;
            result.error = "Object " + std::to_string(objectIndex) + " references a missing mesh.";
            return result;
        }
        if (!IsFinite(object.transform.position) || !IsFinite(object.transform.rotationEuler) ||
            !IsFinite(object.transform.scale)) {
            result.valid = false;
            result.error = "Object " + std::to_string(objectIndex) + " has a non-finite transform.";
            return result;
        }
    }

    if (!IsFinite(scene.camera.position) || !IsFinite(scene.camera.target) ||
        !IsFinite(scene.camera.up) || !IsFinite(scene.camera.verticalFovDegrees) ||
        scene.camera.verticalFovDegrees <= 0.0f || scene.camera.verticalFovDegrees >= 180.0f ||
        scene.camera.nearPlane <= 0.0f || scene.camera.farPlane <= scene.camera.nearPlane) {
        result.valid = false;
        result.error = "Scene camera parameters are invalid.";
        return result;
    }

    for (const auto& material : scene.materials) {
        if (!IsFinite(material.baseColor) || !IsFinite(material.metallic) ||
            !IsFinite(material.roughness) || !IsFinite(material.emissive) ||
            material.metallic < 0.0f || material.metallic > 1.0f ||
            material.roughness < 0.0f || material.roughness > 1.0f ||
            material.emissive < 0.0f) {
            result.valid = false;
            result.error = "Scene contains invalid PBR material values.";
            return result;
        }
    }

    for (const auto& light : scene.lights) {
        if (!IsFinite(light.position) || !IsFinite(light.direction) ||
            !IsFinite(light.color) || !IsFinite(light.intensity) ||
            !IsFinite(light.range) || light.intensity < 0.0f || light.range < 0.0f) {
            result.valid = false;
            result.error = "Scene contains invalid light data.";
            return result;
        }
    }

    if (!IsFinite(scene.environmentColor)) {
        result.valid = false;
        result.error = "Scene environment color contains non-finite values.";
    }
    return result;
}
