#include "scene_model.h"
#include <algorithm>
#include <cmath>
#include <utility>
NwrasEntityId NwrasScene::CreateEntity(const std::string& name,NwrasEntityId parent){return graph_.CreateNode(name,parent);}
bool NwrasScene::DestroyEntity(NwrasEntityId entity){
 if(!graph_.Find(entity))return false;
 const auto children=graph_.ChildrenOf(entity);
 for(auto child:children)DestroyEntity(child);
 auto renderer=meshRenderers_.find(entity);
 if(renderer!=meshRenderers_.end()){
  const auto asset=renderer->second.mesh;meshRenderers_.erase(renderer);bool used=false;
  for(const auto& item:meshRenderers_)if(item.second.mesh==asset){used=true;break;}
  if(!used)meshes_.erase(asset);
 }
 cameras_.erase(entity);lights_.erase(entity);return graph_.DestroyNode(entity);
}
bool NwrasScene::SetEntityTransform(NwrasEntityId entity,const NwrasCoreTransform& t){return graph_.SetLocalTransform(entity,t);}
NwrasScenePrimitiveResult NwrasScene::CreatePrimitiveEntity(const std::string& primitive,NwrasEntityId parent){
 NwrasScenePrimitiveResult result;
 NwrasGeometryResult r;
 if(primitive=="Cube"||primitive=="cube")r=NwrasCreateCube();
 else if(primitive=="Plane"||primitive=="plane")r=NwrasCreatePlane();
 else if(primitive=="UV Sphere"||primitive=="Sphere"||primitive=="sphere"||primitive=="uv_sphere")r=NwrasCreateUvSphere();
 else{result.error="Unknown primitive type.";return result;}
 if(!r.success){result.error=r.error;return result;}
 const auto entity=CreateEntity(r.mesh.name,parent);
 if(entity==NWrasInvalidEntity||!AttachMesh(entity,r.mesh)){
  if(entity!=NWrasInvalidEntity)DestroyEntity(entity);
  result.error="Could not create primitive entity.";return result;
 }
 result.success=true;result.entity=entity;return result;
}
bool NwrasScene::AttachMesh(NwrasEntityId entity,const NwrasMeshData& mesh){
 if(!graph_.Find(entity))return false;std::string error;if(!NwrasValidateMesh(mesh,&error))return false;
 if(nextMeshAsset_==NWrasInvalidMeshAsset)return false;
 NwrasMeshData copy=mesh;if(!copy.bounds.valid)NwrasCalculateBounds(copy);
 const auto asset=nextMeshAsset_++;meshes_.emplace(asset,std::move(copy));
 auto previous=meshRenderers_.find(entity);
 if(previous!=meshRenderers_.end()){
  const auto old=previous->second.mesh;previous->second.mesh=asset;bool used=false;
  for(const auto& item:meshRenderers_)if(item.second.mesh==old){used=true;break;}
  if(!used)meshes_.erase(old);
 }else meshRenderers_.emplace(entity,NwrasMeshRendererComponent{entity,asset,true});
 return true;
}
bool NwrasScene::RemoveMesh(NwrasEntityId entity){
 auto it=meshRenderers_.find(entity);if(it==meshRenderers_.end())return false;
 const auto asset=it->second.mesh;meshRenderers_.erase(it);bool used=false;
 for(const auto& item:meshRenderers_)if(item.second.mesh==asset){used=true;break;}
 if(!used)meshes_.erase(asset);return true;
}
bool NwrasScene::SetMeshVisible(NwrasEntityId entity,bool visible){auto it=meshRenderers_.find(entity);if(it==meshRenderers_.end())return false;it->second.visible=visible;return true;}
bool NwrasScene::AddCamera(const NwrasCameraComponent& c){
 if(!graph_.Find(c.entity)||!std::isfinite(c.verticalFovDegrees)||c.verticalFovDegrees<=1||c.verticalFovDegrees>=179||
 !std::isfinite(c.nearClip)||!std::isfinite(c.farClip)||c.nearClip<=0||c.farClip<=c.nearClip)return false;
 auto value=c;if(value.primary)for(auto& item:cameras_)item.second.primary=false;cameras_[value.entity]=value;return true;
}
bool NwrasScene::AddLight(const NwrasLightComponent& l){
 if(!graph_.Find(l.entity)||!std::isfinite(l.color.x)||!std::isfinite(l.color.y)||!std::isfinite(l.color.z)||
 !std::isfinite(l.intensity)||l.intensity<0||!std::isfinite(l.range)||l.range<=0)return false;
 lights_[l.entity]=l;return true;
}
const NwrasMeshRendererComponent* NwrasScene::MeshRenderer(NwrasEntityId id)const{auto i=meshRenderers_.find(id);return i==meshRenderers_.end()?nullptr:&i->second;}
const NwrasMeshData* NwrasScene::MeshAsset(NwrasMeshAssetId id)const{auto i=meshes_.find(id);return i==meshes_.end()?nullptr:&i->second;}
const NwrasCameraComponent* NwrasScene::Camera(NwrasEntityId id)const{auto i=cameras_.find(id);return i==cameras_.end()?nullptr:&i->second;}
const NwrasLightComponent* NwrasScene::Light(NwrasEntityId id)const{auto i=lights_.find(id);return i==lights_.end()?nullptr:&i->second;}
std::vector<NwrasEntityId> NwrasScene::MeshEntities()const{std::vector<NwrasEntityId> r;r.reserve(meshRenderers_.size());for(const auto& p:meshRenderers_)r.push_back(p.first);std::sort(r.begin(),r.end());return r;}
void NwrasScene::Clear(){graph_.Clear();meshes_.clear();meshRenderers_.clear();cameras_.clear();lights_.clear();nextMeshAsset_=1;}
