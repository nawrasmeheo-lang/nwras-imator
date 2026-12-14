#include "low_end_viewport.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace {
struct Point3 { float x, y, z; };
struct Face {
    std::array<int, 4> indices;
    float depth;
    float light;
};

Point3 Rotate(Point3 p, float yaw, float pitch) {
    const float cy = std::cos(yaw), sy = std::sin(yaw);
    const float cp = std::cos(pitch), sp = std::sin(pitch);
    const float x = p.x * cy + p.z * sy;
    const float z = -p.x * sy + p.z * cy;
    return {x, p.y * cp - z * sp, p.y * sp + z * cp};
}

float Dot(const Point3& a, const Point3& b) {
    return a.x*b.x + a.y*b.y + a.z*b.z;
}

Point3 Sub(const Point3& a, const Point3& b) {
    return {a.x-b.x, a.y-b.y, a.z-b.z};
}

Point3 Cross(const Point3& a, const Point3& b) {
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
}

void DrawNwrasLowEndCubePreview(
    ImDrawList* draw,
    const ImVec2& center,
    float size,
    float yawRadians,
    float pitchRadians) {
    if (!draw || size < 8.0f) return;

    const std::array<Point3, 8> source = {{
        {-1,-1,-1}, {1,-1,-1}, {1,1,-1}, {-1,1,-1},
        {-1,-1, 1}, {1,-1, 1}, {1,1, 1}, {-1,1, 1}
    }};
    std::array<Point3, 8> rotated{};
    std::array<ImVec2, 8> projected{};

    constexpr float cameraDistance = 4.6f;
    for (std::size_t i = 0; i < source.size(); ++i) {
        rotated[i] = Rotate(source[i], yawRadians, pitchRadians);
        const float depth = std::max(1.2f, cameraDistance - rotated[i].z);
        const float perspective = 3.15f / depth;
        projected[i] = ImVec2(
            center.x + rotated[i].x * size * perspective,
            center.y - rotated[i].y * size * perspective);
    }

    // A subtle ground shadow helps the primitive read as a 3D object.
    draw->AddCircleFilled(
        ImVec2(center.x + 2.0f, center.y + size * 0.86f),
        size * 0.25f, IM_COL32(8, 10, 14, 95), 24);

    const std::array<std::array<int, 4>, 6> faceIndices = {{
        {{0,1,2,3}}, {{4,7,6,5}}, {{0,4,5,1}},
        {{3,2,6,7}}, {{0,3,7,4}}, {{1,5,6,2}}
    }};
    const Point3 lightDirection = {-0.35f, 0.78f, 0.52f};
    std::array<Face, 6> faces{};

    for (std::size_t i = 0; i < faceIndices.size(); ++i) {
        const auto& f = faceIndices[i];
        const Point3 normal = Cross(
            Sub(rotated[f[1]], rotated[f[0]]),
            Sub(rotated[f[2]], rotated[f[0]]));
        const float length = std::sqrt(std::max(0.0001f, Dot(normal, normal)));
        const float diffuse = std::max(0.0f, Dot(normal, lightDirection) / length);
        float depth = 0.0f;
        for (int index : f) depth += rotated[index].z * 0.25f;
        faces[i] = {f, depth, 0.34f + diffuse * 0.66f};
    }

    // Painter's order: far faces first, near faces last.
    std::sort(faces.begin(), faces.end(),
        [](const Face& a, const Face& b) { return a.depth < b.depth; });

    const std::array<ImU32, 6> palette = {{
        IM_COL32(104, 111, 125, 255), IM_COL32(224, 112, 63, 255),
        IM_COL32(194, 91, 53, 255), IM_COL32(240, 139, 83, 255),
        IM_COL32(157, 72, 49, 255), IM_COL32(210, 99, 58, 255)
    }};

    for (std::size_t faceIndex = 0; faceIndex < faces.size(); ++faceIndex) {
        const Face& face = faces[faceIndex];
        ImVec2 points[4];
        for (int j = 0; j < 4; ++j) points[j] = projected[face.indices[j]];

        const ImU32 base = palette[faceIndices.size() == 0 ? 0 : faceIndex];
        const int r = static_cast<int>((base >> IM_COL32_R_SHIFT) & 0xff);
        const int g = static_cast<int>((base >> IM_COL32_G_SHIFT) & 0xff);
        const int b = static_cast<int>((base >> IM_COL32_B_SHIFT) & 0xff);
        const float shade = face.light;
        const ImU32 color = IM_COL32(
            static_cast<int>(r * shade),
            static_cast<int>(g * shade),
            static_cast<int>(b * shade), 255);
        draw->AddConvexPolyFilled(points, 4, color);
        const ImU32 edge = IM_COL32(31, 25, 25, 230);
        for (int edgeIndex = 0; edgeIndex < 4; ++edgeIndex)
            draw->AddLine(points[edgeIndex], points[(edgeIndex + 1) % 4], edge, 1.6f);
    }

    draw->AddText(
        ImVec2(center.x - 27.0f, center.y + size * 1.18f),
        IM_COL32(184, 190, 201, 220), "Preview Cube");
}



namespace {
struct RasterVertex { float x,y,depth,invDepth,uOverDepth,vOverDepth; };
struct ClipVertex { Point3 position; NwrasGeometryVec2 uv; };
Point3 TransformScenePoint(const NwrasMat4& m,const NwrasGeometryVec3& p) {
    return {m.value[0]*p.x+m.value[4]*p.y+m.value[8]*p.z+m.value[12],
            m.value[1]*p.x+m.value[5]*p.y+m.value[9]*p.z+m.value[13],
            m.value[2]*p.x+m.value[6]*p.y+m.value[10]*p.z+m.value[14]};
}
ImU32 SceneShade(ImU32 base,float shade) {
    return IM_COL32(static_cast<int>(((base>>IM_COL32_R_SHIFT)&255)*shade),
                    static_cast<int>(((base>>IM_COL32_G_SHIFT)&255)*shade),
                    static_cast<int>(((base>>IM_COL32_B_SHIFT)&255)*shade),255);
}
float Edge(float ax,float ay,float bx,float by,float px,float py) {
    return (px-ax)*(by-ay)-(py-ay)*(bx-ax);
}
}
bool RenderNwrasSceneMeshPreview(const NwrasScene& scene,float yawRadians,float pitchRadians,
    float targetX,float targetY,float targetZ,float cameraDistance,
    NwrasEntityId selectedEntity,int width,int height,std::vector<ImU32>& pixels,std::vector<float>& depthBuffer) {
    if(width<1||height<1||width>1024||height>1024)return false;
    const std::size_t pixelCount=static_cast<std::size_t>(width)*static_cast<std::size_t>(height);
    pixels.resize(pixelCount);
    std::fill(pixels.begin(),pixels.end(),IM_COL32(0,0,0,0));
    depthBuffer.resize(pixelCount);
    std::fill(depthBuffer.begin(),depthBuffer.end(),std::numeric_limits<float>::infinity());
    cameraDistance=std::max(0.5f,std::min(250.0f,cameraDistance));
    constexpr float nearDepth=0.15f;
    const Point3 light={-0.35f,0.78f,0.52f};
    const float focal=3.4f*static_cast<float>(std::min(width,height))*0.62f;
    auto rasterize=[&](const ClipVertex& a,const ClipVertex& b,const ClipVertex& c,ImU32 color,const NwrasTexture2D* texture) {
        const Point3 points[3]={a.position,b.position,c.position};
        RasterVertex s[3];
        for(int i=0;i<3;++i) {
            const float d=cameraDistance-points[i].z;
            if(d<nearDepth)return;
            const float invDepth=1.0f/d;
            const float u=i==0?a.uv.x:(i==1?b.uv.x:c.uv.x);
            const float v=i==0?a.uv.y:(i==1?b.uv.y:c.uv.y);
            s[i]={width*0.5f+points[i].x*focal/d,
                  height*0.5f-points[i].y*focal/d,d,invDepth,u*invDepth,v*invDepth};
        }
        const float area=Edge(s[0].x,s[0].y,s[1].x,s[1].y,s[2].x,s[2].y);
        if(std::fabs(area)<0.00001f)return;
        const int minX=std::max(0,static_cast<int>(std::floor(std::min({s[0].x,s[1].x,s[2].x}))));
        const int maxX=std::min(width-1,static_cast<int>(std::ceil(std::max({s[0].x,s[1].x,s[2].x}))));
        const int minY=std::max(0,static_cast<int>(std::floor(std::min({s[0].y,s[1].y,s[2].y}))));
        const int maxY=std::min(height-1,static_cast<int>(std::ceil(std::max({s[0].y,s[1].y,s[2].y}))));
        for(int y=minY;y<=maxY;++y)for(int x=minX;x<=maxX;++x) {
            const float px=x+0.5f,py=y+0.5f;
            const float w0=Edge(s[1].x,s[1].y,s[2].x,s[2].y,px,py)/area;
            const float w1=Edge(s[2].x,s[2].y,s[0].x,s[0].y,px,py)/area;
            const float w2=1.0f-w0-w1;
            if(w0<-0.0001f||w1<-0.0001f||w2<-0.0001f)continue;
            const float z=w0*s[0].depth+w1*s[1].depth+w2*s[2].depth;
            const std::size_t index=static_cast<std::size_t>(y)*width+x;
            if(z>=depthBuffer[index])continue;
            depthBuffer[index]=z;
            if(texture) {
                const float reciprocal=w0*s[0].invDepth+w1*s[1].invDepth+w2*s[2].invDepth;
                if(reciprocal>1.0e-8f) {
                    const float u=(w0*s[0].uOverDepth+w1*s[1].uOverDepth+w2*s[2].uOverDepth)/reciprocal;
                    const float v=(w0*s[0].vOverDepth+w1*s[1].vOverDepth+w2*s[2].vOverDepth)/reciprocal;
                    const auto texel=NwrasSampleTexture(*texture,u,v);
                    const int red=static_cast<int>(((color>>IM_COL32_R_SHIFT)&255)*texel.r);
                    const int green=static_cast<int>(((color>>IM_COL32_G_SHIFT)&255)*texel.g);
                    const int blue=static_cast<int>(((color>>IM_COL32_B_SHIFT)&255)*texel.b);
                    pixels[index]=IM_COL32(red,green,blue,static_cast<int>(texel.a*255.0f));
                } else pixels[index]=color;
            } else pixels[index]=color;
        }
    };
    for(const auto entity:scene.MeshEntities()) {
        const auto* node=scene.Graph().Find(entity);
        const auto* renderer=scene.MeshRenderer(entity);
        if(!node||!node->enabled||!renderer||!renderer->visible)continue;
        const auto* mesh=scene.MeshAsset(renderer->mesh);
        if(!mesh)continue;
        const auto world=scene.Graph().WorldMatrix(entity);
        const auto* material=scene.Material(renderer->material);
        const NwrasTexture2D* texture=material?scene.Texture(material->baseColorTexture):nullptr;
        const float selectionTint=entity==selectedEntity?1.18f:1.0f;
        const NwrasColor4 baseColor=material?material->baseColor:NwrasColor4{0.74f,0.41f,0.27f,1.0f};
        const ImU32 base=IM_COL32(std::min(255,static_cast<int>(baseColor.r*255.0f*selectionTint)),
            std::min(255,static_cast<int>(baseColor.g*255.0f*selectionTint)),
            std::min(255,static_cast<int>(baseColor.b*255.0f*selectionTint)),
            static_cast<int>(baseColor.a*255.0f));
        for(std::size_t i=0;i+2<mesh->indices.size();i+=3) {
            const auto ia=mesh->indices[i],ib=mesh->indices[i+1],ic=mesh->indices[i+2];
            if(ia>=mesh->vertices.size()||ib>=mesh->vertices.size()||ic>=mesh->vertices.size())continue;
            ClipVertex polygon[3];
            const std::uint32_t indices[3]={ia,ib,ic};
            for(int k=0;k<3;++k) {
                const Point3 worldPoint=TransformScenePoint(world,mesh->vertices[indices[k]].position);
                polygon[k].position=Rotate({worldPoint.x-targetX,worldPoint.y-targetY,worldPoint.z-targetZ},yawRadians,pitchRadians);
                polygon[k].uv=mesh->vertices[indices[k]].uv;
            }
            ClipVertex clipped[4];
            int clippedCount=0;
            for(int k=0;k<3;++k) {
                const auto& current=polygon[k].position;
                const auto& previous=polygon[(k+2)%3].position;
                const float dc=cameraDistance-current.z,dp=cameraDistance-previous.z;
                const bool currentInside=dc>=nearDepth,previousInside=dp>=nearDepth;
                if(currentInside!=previousInside) {
                    const float t=(nearDepth-dp)/(dc-dp);
                    const auto& previousUv=polygon[(k+2)%3].uv;
                    const auto& currentUv=polygon[k].uv;
                    clipped[clippedCount++]={{previous.x+(current.x-previous.x)*t,
                                               previous.y+(current.y-previous.y)*t,
                                               previous.z+(current.z-previous.z)*t},
                                              {previousUv.x+(currentUv.x-previousUv.x)*t,
                                               previousUv.y+(currentUv.y-previousUv.y)*t}};
                }
                if(currentInside)clipped[clippedCount++]={current};
            }
            if(clippedCount<3)continue;
            const Point3 normal=Cross(Sub(polygon[1].position,polygon[0].position),
                                      Sub(polygon[2].position,polygon[0].position));
            const float nl=std::sqrt(std::max(0.0001f,Dot(normal,normal)));
            const float shade=0.28f+std::max(0.0f,Dot(normal,light)/nl)*0.72f;
            const ImU32 color=SceneShade(base,shade);
            for(int k=1;k+1<clippedCount;++k)
                rasterize(clipped[0],clipped[k],clipped[k+1],color,texture);
        }
    }
    return true;
}


bool PickNwrasSceneMesh(const NwrasScene& scene,float yawRadians,float pitchRadians,
    float targetX,float targetY,float targetZ,float cameraDistance,
    int width,int height,float pixelX,float pixelY,NwrasEntityId& pickedEntity) {
    if(width<1||height<1||cameraDistance<=0.0f||pixelX<0.0f||pixelY<0.0f||
       pixelX>=width||pixelY>=height)return false;
    const float focal=3.4f*static_cast<float>(std::min(width,height))*0.62f;
    if(focal<=0.0f)return false;
    Point3 rayOrigin={0.0f,0.0f,cameraDistance};
    Point3 rayDirection={(pixelX-width*0.5f)/focal,
                         -(pixelY-height*0.5f)/focal,-1.0f};
    const float rayLength=std::sqrt(Dot(rayDirection,rayDirection));
    rayDirection={rayDirection.x/rayLength,rayDirection.y/rayLength,rayDirection.z/rayLength};
    float nearest=std::numeric_limits<float>::infinity();
    NwrasEntityId nearestEntity=NWrasInvalidEntity;
    for(const auto entity:scene.MeshEntities()) {
        const auto* node=scene.Graph().Find(entity);
        const auto* renderer=scene.MeshRenderer(entity);
        if(!node||!node->enabled||!renderer||!renderer->visible)continue;
        const auto* mesh=scene.MeshAsset(renderer->mesh);
        if(!mesh)continue;
        const auto world=scene.Graph().WorldMatrix(entity);
        for(std::size_t i=0;i+2<mesh->indices.size();i+=3) {
            const auto ia=mesh->indices[i],ib=mesh->indices[i+1],ic=mesh->indices[i+2];
            if(ia>=mesh->vertices.size()||ib>=mesh->vertices.size()||ic>=mesh->vertices.size())continue;
            Point3 v[3];
            const std::uint32_t indices[3]={ia,ib,ic};
            for(int k=0;k<3;++k) {
                const Point3 wp=TransformScenePoint(world,mesh->vertices[indices[k]].position);
                v[k]=Rotate({wp.x-targetX,wp.y-targetY,wp.z-targetZ},yawRadians,pitchRadians);
            }
            const Point3 edge1=Sub(v[1],v[0]),edge2=Sub(v[2],v[0]);
            const Point3 pvec=Cross(rayDirection,edge2);
            const float determinant=Dot(edge1,pvec);
            if(std::fabs(determinant)<1.0e-7f)continue;
            const float inverse=1.0f/determinant;
            const Point3 tvec=Sub(rayOrigin,v[0]);
            const float u=Dot(tvec,pvec)*inverse;
            if(u<0.0f||u>1.0f)continue;
            const Point3 qvec=Cross(tvec,edge1);
            const float vCoord=Dot(rayDirection,qvec)*inverse;
            if(vCoord<0.0f||u+vCoord>1.0f)continue;
            const float distance=Dot(edge2,qvec)*inverse;
            if(distance<=0.0f||distance>=nearest)continue;
            const float hitZ=rayOrigin.z+rayDirection.z*distance;
            if(cameraDistance-hitZ<0.15f)continue;
            nearest=distance;
            nearestEntity=entity;
        }
    }
    if(nearestEntity==NWrasInvalidEntity)return false;
    pickedEntity=nearestEntity;
    return true;
}
