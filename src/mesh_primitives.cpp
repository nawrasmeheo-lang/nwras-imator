#include "mesh_primitives.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
constexpr float kPi=3.14159265358979323846f;
NwrasGeometryResult Failure(const char* message) {
    NwrasGeometryResult r; r.error=message; return r;
}
void Finish(NwrasMeshData& mesh, NwrasGeometryResult& result) {
    NwrasCalculateBounds(mesh);
    std::string error;
    if (!NwrasValidateMesh(mesh,&error)) { result.error=error; return; }
    result.success=true;
    result.mesh=std::move(mesh);
}
}

void NwrasCalculateBounds(NwrasMeshData& mesh) {
    mesh.bounds={};
    if (mesh.vertices.empty()) return;
    const float inf=std::numeric_limits<float>::infinity();
    mesh.bounds.minimum={inf,inf,inf};
    mesh.bounds.maximum={-inf,-inf,-inf};
    for (const auto& v:mesh.vertices) {
        mesh.bounds.minimum.x=std::min(mesh.bounds.minimum.x,v.position.x);
        mesh.bounds.minimum.y=std::min(mesh.bounds.minimum.y,v.position.y);
        mesh.bounds.minimum.z=std::min(mesh.bounds.minimum.z,v.position.z);
        mesh.bounds.maximum.x=std::max(mesh.bounds.maximum.x,v.position.x);
        mesh.bounds.maximum.y=std::max(mesh.bounds.maximum.y,v.position.y);
        mesh.bounds.maximum.z=std::max(mesh.bounds.maximum.z,v.position.z);
    }
    mesh.bounds.valid=true;
}

bool NwrasValidateMesh(const NwrasMeshData& mesh, std::string* error) {
    auto fail=[&](const char* message){if(error)*error=message;return false;};
    if(mesh.vertices.empty()) return fail("Mesh has no vertices.");
    if(mesh.indices.empty() || mesh.indices.size()%3!=0) return fail("Mesh indices must contain complete triangles.");
    for(const auto& v:mesh.vertices) {
        const float values[]={v.position.x,v.position.y,v.position.z,v.normal.x,v.normal.y,v.normal.z,v.uv.x,v.uv.y};
        for(float value:values) if(!std::isfinite(value)) return fail("Mesh contains a non-finite vertex attribute.");
    }
    for(std::uint32_t index:mesh.indices)
        if(index>=mesh.vertices.size()) return fail("Mesh index is outside the vertex array.");
    return true;
}

NwrasGeometryResult NwrasCreateCube(float size) {
    if(!std::isfinite(size)||size<=0.0f) return Failure("Cube size must be positive and finite.");
    NwrasMeshData mesh; mesh.name="Cube";
    const float h=size*0.5f;
    const NwrasGeometryVec3 positions[6][4]={
        {{-h,-h,h},{h,-h,h},{h,h,h},{-h,h,h}},
        {{h,-h,-h},{-h,-h,-h},{-h,h,-h},{h,h,-h}},
        {{h,-h,h},{h,-h,-h},{h,h,-h},{h,h,h}},
        {{-h,-h,-h},{-h,-h,h},{-h,h,h},{-h,h,-h}},
        {{-h,h,h},{h,h,h},{h,h,-h},{-h,h,-h}},
        {{-h,-h,-h},{h,-h,-h},{h,-h,h},{-h,-h,h}}
    };
    const NwrasGeometryVec3 normals[6]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
    const NwrasGeometryVec2 uv[4]={{0,0},{1,0},{1,1},{0,1}};
    for(int face=0;face<6;++face) {
        const std::uint32_t base=static_cast<std::uint32_t>(mesh.vertices.size());
        for(int corner=0;corner<4;++corner) mesh.vertices.push_back({positions[face][corner],normals[face],uv[corner]});
        const std::uint32_t ix[]={base,base+1,base+2,base,base+2,base+3};
        mesh.indices.insert(mesh.indices.end(),ix,ix+6);
    }
    NwrasGeometryResult result; Finish(mesh,result); return result;
}

NwrasGeometryResult NwrasCreatePlane(float width,float depth,std::uint32_t subdivisions) {
    if(!std::isfinite(width)||!std::isfinite(depth)||width<=0||depth<=0) return Failure("Plane dimensions must be positive and finite.");
    if(subdivisions<1||subdivisions>512) return Failure("Plane subdivisions must be between 1 and 512.");
    NwrasMeshData mesh; mesh.name="Plane";
    const std::uint32_t side=subdivisions+1;
    mesh.vertices.reserve(static_cast<std::size_t>(side)*side);
    for(std::uint32_t z=0;z<=subdivisions;++z) for(std::uint32_t x=0;x<=subdivisions;++x) {
        const float u=static_cast<float>(x)/subdivisions, v=static_cast<float>(z)/subdivisions;
        mesh.vertices.push_back({{(u-0.5f)*width,0,(v-0.5f)*depth},{0,1,0},{u,v}});
    }
    for(std::uint32_t z=0;z<subdivisions;++z) for(std::uint32_t x=0;x<subdivisions;++x) {
        const std::uint32_t a=z*side+x,b=a+1,c=a+side,d=c+1;
        const std::uint32_t ix[]={a,c,b,b,c,d};
        mesh.indices.insert(mesh.indices.end(),ix,ix+6);
    }
    NwrasGeometryResult result; Finish(mesh,result); return result;
}

NwrasGeometryResult NwrasCreateUvSphere(float radius,std::uint32_t rings,std::uint32_t segments) {
    if(!std::isfinite(radius)||radius<=0) return Failure("Sphere radius must be positive and finite.");
    if(rings<2||rings>512||segments<3||segments>1024) return Failure("Sphere rings or segments are outside supported limits.");
    NwrasMeshData mesh; mesh.name="UV Sphere";
    const std::uint32_t row=segments+1;
    mesh.vertices.reserve(static_cast<std::size_t>(rings+1)*row);
    for(std::uint32_t y=0;y<=rings;++y) {
        const float v=static_cast<float>(y)/rings;
        const float phi=v*kPi;
        for(std::uint32_t x=0;x<=segments;++x) {
            const float u=static_cast<float>(x)/segments;
            const float theta=u*2.0f*kPi;
            const NwrasGeometryVec3 n={std::sin(phi)*std::cos(theta),std::cos(phi),std::sin(phi)*std::sin(theta)};
            mesh.vertices.push_back({{n.x*radius,n.y*radius,n.z*radius},n,{u,1.0f-v}});
        }
    }
    for(std::uint32_t y=0;y<rings;++y) for(std::uint32_t x=0;x<segments;++x) {
        const std::uint32_t a=y*row+x,b=a+row,c=a+1,d=b+1;
        const std::uint32_t ix[]={a,b,c,c,b,d};
        mesh.indices.insert(mesh.indices.end(),ix,ix+6);
    }
    NwrasGeometryResult result; Finish(mesh,result); return result;
}
