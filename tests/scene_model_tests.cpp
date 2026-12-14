#include "scene_model.h"
#include <cassert>
#include <iostream>
int main(){
 {NwrasScene s;auto root=s.CreateEntity("Collection");auto c=s.CreatePrimitiveEntity("Cube",root);auto p=s.CreatePrimitiveEntity("Plane",root);auto u=s.CreatePrimitiveEntity("UV Sphere",root);
 assert(c.success&&p.success&&u.success&&c.entity!=NWrasInvalidEntity&&p.entity!=NWrasInvalidEntity&&u.entity!=NWrasInvalidEntity&&s.EntityCount()==4&&s.MeshAssetCount()==3);
 auto ids=s.MeshEntities();assert(ids.size()==3);for(auto id:ids){auto* comp=s.MeshRenderer(id);assert(comp&&comp->visible);auto* mesh=s.MeshAsset(comp->mesh);assert(mesh&&NwrasValidateMesh(*mesh));}
 assert(s.DestroyEntity(root)&&s.EntityCount()==0&&s.MeshAssetCount()==0);}
 {NwrasScene s;auto a=s.CreateEntity("A"),b=s.CreateEntity("B");auto cube=NwrasCreateCube();assert(cube.success&&s.AttachMesh(a,cube.mesh)&&s.AttachMesh(b,cube.mesh));
 auto aid=s.MeshRenderer(a)->mesh;assert(s.MeshRenderer(b)->mesh!=aid);assert(s.SetMeshVisible(a,false)&&!s.MeshRenderer(a)->visible);assert(s.RemoveMesh(a));assert(s.MeshAsset(s.MeshRenderer(b)->mesh));}
 {NwrasScene s;auto a=s.CreateEntity("Camera A"),b=s.CreateEntity("Camera B");assert(s.AddCamera({a,60,.1f,500,true}));assert(s.AddCamera({b,45,.2f,250,true}));assert(!s.Camera(a)->primary&&s.Camera(b)->primary);assert(!s.AddCamera({a,180,.1f,10,false}));
 auto l=s.CreateEntity("Key Light");assert(s.AddLight({l,NwrasLightComponent::Type::Directional,{1,.9f,.8f},2,100}));assert(s.Light(l));assert(s.DestroyEntity(b)&&!s.Camera(b));}
 {NwrasScene s;auto cube=s.CreatePrimitiveEntity("Cube");assert(cube.success);
 auto texture=s.CreateTexture(NwrasCreateCheckerTexture(8,8,2));assert(texture!=NWrasInvalidTexture);
 NwrasSurfaceMaterial material;material.name="Test Checker";material.baseColorTexture=texture;
 auto materialId=s.CreateMaterial(material);assert(materialId!=NWrasInvalidMaterial);
 assert(s.SetMaterial(cube.entity,materialId));
 const auto* renderer=s.MeshRenderer(cube.entity);assert(renderer&&renderer->material==materialId);
 assert(s.Material(materialId)&&s.Texture(texture));
 assert(!s.SetMaterial(cube.entity,9999));}
 {NwrasScene s;assert(!s.CreatePrimitiveEntity("Torus").success);auto e=s.CreateEntity("Mesh");NwrasMeshData invalid;assert(!s.AttachMesh(e,invalid));assert(!s.SetMeshVisible(999,true));}
 std::cout<<"Scene model tests passed.\n";return 0;
}
