#include "cpu_renderer.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
struct V3 { float x,y,z; };
V3 Add(V3 a,V3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V3 Sub(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V3 Mul(V3 a,float s){return {a.x*s,a.y*s,a.z*s};}
float Dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V3 Cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float Length(V3 a){return std::sqrt(std::max(0.0f,Dot(a,a)));}
V3 Normalize(V3 a){const float l=Length(a);return l>1e-8f?Mul(a,1.0f/l):V3{0,0,0};}
V3 From(NwrasVec3 a){return {a.x,a.y,a.z};}
V3 RotateEuler(V3 p,V3 r){
    constexpr float k=0.01745329251994329577f;
    const float cx=std::cos(r.x*k),sx=std::sin(r.x*k);
    const float cy=std::cos(r.y*k),sy=std::sin(r.y*k);
    const float cz=std::cos(r.z*k),sz=std::sin(r.z*k);
    V3 x={p.x,p.y*cx-p.z*sx,p.y*sx+p.z*cx};
    V3 y={x.x*cy+x.z*sy,x.y,-x.x*sy+x.z*cy};
    return {y.x*cz-y.y*sz,y.x*sz+y.y*cz,y.z};
}
struct Ray{V3 o,d;};
struct Tri{V3 a,b,c,n,color;float roughness,metallic;};
struct Hit{float t=std::numeric_limits<float>::infinity();V3 p,n,color;float roughness=0.5f,metallic=0;bool found=false;};
bool Intersect(const Ray&r,const Tri&t,float maxT,float&distance){
    const V3 e1=Sub(t.b,t.a),e2=Sub(t.c,t.a),p=Cross(r.d,e2);
    const float det=Dot(e1,p);if(std::fabs(det)<1e-7f)return false;
    const float inv=1.0f/det;const V3 s=Sub(r.o,t.a);
    const float u=Dot(s,p)*inv;if(u<0||u>1)return false;
    const V3 q=Cross(s,e1);const float v=Dot(r.d,q)*inv;
    if(v<0||u+v>1)return false;
    const float d=Dot(e2,q)*inv;if(d<1e-4f||d>=maxT)return false;
    distance=d;return true;
}
Hit Trace(const Ray&r,const std::vector<Tri>&tris){
    Hit h;
    for(const auto&t:tris){float d;if(Intersect(r,t,h.t,d)){h.t=d;h.p=Add(r.o,Mul(r.d,d));h.n=Dot(t.n,r.d)<0?t.n:Mul(t.n,-1);h.color=t.color;h.roughness=t.roughness;h.metallic=t.metallic;h.found=true;}}
    return h;
}
V3 RotateCamera(V3 v,V3 right,V3 up,V3 forward){return Add(Add(Mul(right,v.x),Mul(up,v.y)),Mul(forward,v.z));}
float Clamp01(float x){return std::max(0.0f,std::min(1.0f,x));}
}

bool NwrasCpuRenderer::Render(const NwrasRenderScene& scene,const NwrasCpuRenderSettings& s,NwrasCpuRenderResult& out) const {
    out={};
    const auto validation=ValidateNwrasRenderScene(scene);
    if(!validation.valid){out.error=validation.error;return false;}
    if(s.width<1||s.height<1||s.width>2048||s.height>2048||
       s.samplesPerPixel<1||s.samplesPerPixel>4096||s.maxBounces<0||s.maxBounces>4||
       !std::isfinite(s.ambientStrength)||s.ambientStrength<0||s.ambientStrength>1){
        out.error="Invalid CPU renderer settings (size <= 2048, samples <= 4096, bounces <= 4).";return false;
    }
    std::vector<Tri> tris;
    for(const auto&o:scene.objects){
        if(!o.visible||o.meshIndex>=scene.meshes.size())continue;
        const auto&m=scene.meshes[o.meshIndex];
        const NwrasMaterial* mat=m.materialIndex<scene.materials.size()?&scene.materials[m.materialIndex]:nullptr;
        const V3 color=mat?V3{mat->baseColor.x,mat->baseColor.y,mat->baseColor.z}:V3{0.8f,0.8f,0.8f};
        const float rough=mat?mat->roughness:0.5f,metal=mat?mat->metallic:0.0f;
        for(std::size_t i=0;i+2<m.indices.size();i+=3){
            const auto ia=m.indices[i],ib=m.indices[i+1],ic=m.indices[i+2];
            if(ia>=m.vertices.size()||ib>=m.vertices.size()||ic>=m.vertices.size())continue;
            auto point=[&](std::uint32_t index){const auto&p=m.vertices[index].position;V3 q={p.x*o.transform.scale.x,p.y*o.transform.scale.y,p.z*o.transform.scale.z};q=RotateEuler(q,From(o.transform.rotationEuler));return Add(q,From(o.transform.position));};
            Tri t;t.a=point(ia);t.b=point(ib);t.c=point(ic);t.n=Normalize(Cross(Sub(t.b,t.a),Sub(t.c,t.a)));t.color=color;t.roughness=rough;t.metallic=metal;tris.push_back(t);
        }
    }
    if(tris.empty()){out.error="Scene has no renderable triangles.";return false;}
    const V3 cam=From(scene.camera.position),target=From(scene.camera.target);
    const V3 forward=Normalize(Sub(target,cam));
    V3 right=Normalize(Cross(forward,From(scene.camera.up)));
    if(Length(right)<1e-6f)right={1,0,0};
    const V3 up=Normalize(Cross(right,forward));
    constexpr float pi=3.14159265358979323846f;
    const float tanHalf=std::tan(scene.camera.verticalFovDegrees*pi/360.0f);
    const float aspect=static_cast<float>(s.width)/s.height;
    out.width=s.width;out.height=s.height;
    out.rgba.resize(static_cast<std::size_t>(s.width)*s.height*4);
    for(int y=0;y<s.height;++y)for(int x=0;x<s.width;++x){
        V3 accumulated{};
        for(int sample=0;sample<s.samplesPerPixel;++sample){
            const float jx=s.samplesPerPixel==1?0.5f:(static_cast<float>((sample*17)%s.samplesPerPixel)+0.5f)/s.samplesPerPixel;
            const float jy=s.samplesPerPixel==1?0.5f:(static_cast<float>((sample*29)%s.samplesPerPixel)+0.5f)/s.samplesPerPixel;
            const float nx=(2.0f*(x+jx)/s.width-1.0f)*aspect*tanHalf;
            const float ny=(1.0f-2.0f*(y+jy)/s.height)*tanHalf;
            Ray ray{cam,Normalize(Add(forward,RotateCamera({nx,ny,0},right,up,forward)))};
            V3 radiance{scene.environmentColor.x,scene.environmentColor.y,scene.environmentColor.z};
            const Hit hit=Trace(ray,tris);
            ++out.raysCast;
            if(hit.found){
                radiance=Mul(hit.color,s.ambientStrength);
                for(const auto&light:scene.lights){
                    V3 toLight;float attenuation=1.0f;
                    if(light.type==NwrasLightType::Directional)toLight=Mul(Normalize(From(light.direction)),-1.0f);
                    else {const V3 delta=Sub(From(light.position),hit.p);const float distance=Length(delta);if(distance<1e-4f)continue;toLight=Mul(delta,1.0f/distance);attenuation=1.0f/std::max(1.0f,distance*distance);if(light.range>0&&distance>light.range)continue;}
                    const float ndotl=std::max(0.0f,Dot(hit.n,toLight));if(ndotl<=0)continue;
                    bool blocked=false;
                    if(s.shadows){Ray shadow{Add(hit.p,Mul(hit.n,0.001f)),toLight};for(const auto&t:tris){float d;if(Intersect(shadow,t,light.type==NwrasLightType::Directional?1e20f:Length(Sub(From(light.position),hit.p)),d)){blocked=true;break;}}}
                    if(!blocked){const V3 lc=From(light.color);const float power=light.intensity*0.001f*attenuation*ndotl; radiance=Add(radiance,Mul({hit.color.x*lc.x,hit.color.y*lc.y,hit.color.z*lc.z},power));}
                }
                if(s.maxBounces>0){const float bounce=s.ambientStrength*(1.0f-hit.roughness*0.35f);radiance=Add(radiance,Mul(hit.color,bounce*0.35f));}
            }
            accumulated=Add(accumulated,radiance);
        }
        accumulated=Mul(accumulated,1.0f/s.samplesPerPixel);
        const std::size_t index=(static_cast<std::size_t>(y)*s.width+x)*4;
        out.rgba[index]=static_cast<std::uint8_t>(255.0f*Clamp01(std::pow(std::max(0.0f,accumulated.x),1.0f/2.2f)));
        out.rgba[index+1]=static_cast<std::uint8_t>(255.0f*Clamp01(std::pow(std::max(0.0f,accumulated.y),1.0f/2.2f)));
        out.rgba[index+2]=static_cast<std::uint8_t>(255.0f*Clamp01(std::pow(std::max(0.0f,accumulated.z),1.0f/2.2f)));
        out.rgba[index+3]=255;
    }
    out.success=true;return true;
}
