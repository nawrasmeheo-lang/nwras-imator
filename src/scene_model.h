#pragma once
#include "engine_core.h"
#include "mesh_primitives.h"
#include "material_system.h"
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>
using NwrasMeshAssetId = std::uint32_t;
constexpr NwrasMeshAssetId NWrasInvalidMeshAsset = 0;
struct NwrasMeshRendererComponent { NwrasEntityId entity=NWrasInvalidEntity; NwrasMeshAssetId mesh=NWrasInvalidMeshAsset; bool visible=true; NwrasMaterialId material=NWrasInvalidMaterial; };
struct NwrasCameraComponent { NwrasEntityId entity=NWrasInvalidEntity; float verticalFovDegrees=60.0f; float nearClip=0.1f; float farClip=1000.0f; bool primary=false; };
struct NwrasLightComponent {
 NwrasEntityId entity=NWrasInvalidEntity;
 enum class Type { Directional, Point, Spot };
 Type type=Type::Point; NwrasGeometryVec3 color{1,1,1}; float intensity=1.0f; float range=10.0f;
};
struct NwrasScenePrimitiveResult { bool success=false; std::string error; NwrasEntityId entity=NWrasInvalidEntity; };
class NwrasScene {
public:
 NwrasEntityId CreateEntity(const std::string& name,NwrasEntityId parent=NWrasInvalidEntity);
 bool DestroyEntity(NwrasEntityId entity);
 bool SetEntityTransform(NwrasEntityId entity,const NwrasCoreTransform& transform);
 NwrasScenePrimitiveResult CreatePrimitiveEntity(const std::string& primitive,NwrasEntityId parent=NWrasInvalidEntity);
 bool AttachMesh(NwrasEntityId entity,const NwrasMeshData& mesh);
 bool RemoveMesh(NwrasEntityId entity);
 bool SetMeshVisible(NwrasEntityId entity,bool visible);
 NwrasTextureId CreateTexture(const NwrasTexture2D& texture);
 NwrasMaterialId CreateMaterial(const NwrasSurfaceMaterial& material);
 bool SetMaterial(NwrasEntityId entity,NwrasMaterialId material);
 NwrasSurfaceMaterial* Material(NwrasMaterialId material);
 const NwrasSurfaceMaterial* Material(NwrasMaterialId material) const;
 const NwrasTexture2D* Texture(NwrasTextureId texture) const;
 bool AddCamera(const NwrasCameraComponent& camera);
 bool AddLight(const NwrasLightComponent& light);
 const NwrasMeshRendererComponent* MeshRenderer(NwrasEntityId entity) const;
 const NwrasMeshData* MeshAsset(NwrasMeshAssetId asset) const;
 const NwrasCameraComponent* Camera(NwrasEntityId entity) const;
 const NwrasLightComponent* Light(NwrasEntityId entity) const;
 const NwrasSceneGraph& Graph() const { return graph_; }
 NwrasSceneGraph& Graph() { return graph_; }
 std::size_t EntityCount() const { return graph_.Size(); }
 std::size_t MeshAssetCount() const { return meshes_.size(); }
 std::vector<NwrasEntityId> MeshEntities() const;
 void Clear();
private:
 NwrasSceneGraph graph_;
 NwrasMeshAssetId nextMeshAsset_=1;
 NwrasTextureId nextTexture_=1;
 NwrasMaterialId nextMaterial_=1;
 std::unordered_map<NwrasMeshAssetId,NwrasMeshData> meshes_;
 std::unordered_map<NwrasEntityId,NwrasMeshRendererComponent> meshRenderers_;
 std::unordered_map<NwrasTextureId,NwrasTexture2D> textures_;
 std::unordered_map<NwrasMaterialId,NwrasSurfaceMaterial> materials_;
 std::unordered_map<NwrasEntityId,NwrasCameraComponent> cameras_;
 std::unordered_map<NwrasEntityId,NwrasLightComponent> lights_;
};
