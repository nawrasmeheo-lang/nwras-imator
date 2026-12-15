#include "animation_system.h"
#include <algorithm>
#include <cmath>

namespace {
bool Finite(float v){return std::isfinite(v);}
bool Valid(const NwrasCoreTransform&t){
 return Finite(t.position.x)&&Finite(t.position.y)&&Finite(t.position.z)&&
 Finite(t.scale.x)&&Finite(t.scale.y)&&Finite(t.scale.z)&&
 Finite(t.rotation.x)&&Finite(t.rotation.y)&&Finite(t.rotation.z)&&Finite(t.rotation.w);
}
NwrasQuaternion Normalize(NwrasQuaternion q){
 const float l=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
 if(l<1e-8f)return {};
 q.x/=l;q.y/=l;q.z/=l;q.w/=l;return q;
}
NwrasQuaternion Slerp(NwrasQuaternion a,NwrasQuaternion b,float t){
 a=Normalize(a);b=Normalize(b);
 float dot=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;
 if(dot<0){dot=-dot;b.x=-b.x;b.y=-b.y;b.z=-b.z;b.w=-b.w;}
 if(dot>0.9995f)return Normalize({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,a.w+(b.w-a.w)*t});
 dot=std::max(-1.0f,std::min(1.0f,dot));
 const float theta=std::acos(dot),sinTheta=std::sin(theta);
 const float wa=std::sin((1-t)*theta)/sinTheta,wb=std::sin(t*theta)/sinTheta;
 return Normalize({a.x*wa+b.x*wb,a.y*wa+b.y*wb,a.z*wa+b.z*wb,a.w*wa+b.w*wb});
}
float Lerp(float a,float b,float t){return a+(b-a)*t;}
}
bool NwrasAnimationSystem::InsertKey(NwrasEntityId entity,int frame,const NwrasCoreTransform& value){
 if(entity==NWrasInvalidEntity||frame<1||!Valid(value))return false;
 auto& keys=tracks_[entity];
 auto it=std::lower_bound(keys.begin(),keys.end(),frame,[](const NwrasAnimationKey&k,int f){return k.frame<f;});
 if(it!=keys.end()&&it->frame==frame)it->transform=value;
 else keys.insert(it,{frame,value});
 return true;
}
bool NwrasAnimationSystem::RemoveKey(NwrasEntityId entity,int frame){
 auto it=tracks_.find(entity);if(it==tracks_.end())return false;
 auto& keys=it->second;auto key=std::lower_bound(keys.begin(),keys.end(),frame,[](const NwrasAnimationKey&k,int f){return k.frame<f;});
 if(key==keys.end()||key->frame!=frame)return false;
 keys.erase(key);if(keys.empty())tracks_.erase(it);return true;
}
bool NwrasAnimationSystem::RemoveTrack(NwrasEntityId entity){return tracks_.erase(entity)>0;}
bool NwrasAnimationSystem::Evaluate(NwrasEntityId entity,int frame,NwrasCoreTransform& result,NwrasInterpolation mode)const{
 auto it=tracks_.find(entity);if(it==tracks_.end()||it->second.empty()||frame<1)return false;
 const auto& keys=it->second;
 auto upper=std::lower_bound(keys.begin(),keys.end(),frame,[](const NwrasAnimationKey&k,int f){return k.frame<f;});
 if(upper==keys.begin()){result=upper->transform;return true;}
 if(upper==keys.end()){result=keys.back().transform;return true;}
 if(upper->frame==frame){result=upper->transform;return true;}
 const auto& b=*upper;const auto& a=*(upper-1);
 if(mode==NwrasInterpolation::Step){result=a.transform;return true;}
 const float t=static_cast<float>(frame-a.frame)/static_cast<float>(b.frame-a.frame);
 result.position={Lerp(a.transform.position.x,b.transform.position.x,t),Lerp(a.transform.position.y,b.transform.position.y,t),Lerp(a.transform.position.z,b.transform.position.z,t)};
 result.scale={Lerp(a.transform.scale.x,b.transform.scale.x,t),Lerp(a.transform.scale.y,b.transform.scale.y,t),Lerp(a.transform.scale.z,b.transform.scale.z,t)};
 result.rotation=Slerp(a.transform.rotation,b.transform.rotation,t);
 return true;
}
std::size_t NwrasAnimationSystem::KeyCount(NwrasEntityId entity)const{auto i=tracks_.find(entity);return i==tracks_.end()?0:i->second.size();}
const std::vector<NwrasAnimationKey>* NwrasAnimationSystem::Keys(NwrasEntityId entity)const{auto i=tracks_.find(entity);return i==tracks_.end()?nullptr:&i->second;}
std::vector<NwrasEntityId> NwrasAnimationSystem::AnimatedEntities()const{std::vector<NwrasEntityId> ids;ids.reserve(tracks_.size());for(const auto&p:tracks_)ids.push_back(p.first);std::sort(ids.begin(),ids.end());return ids;}
void NwrasAnimationSystem::Clear(){tracks_.clear();}
