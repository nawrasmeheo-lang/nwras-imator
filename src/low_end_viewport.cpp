#include "low_end_viewport.h"

#include <algorithm>
#include <array>
#include <cmath>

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
struct ScenePreviewTriangle { ImVec2 p[3]; float depth=0.0f; ImU32 color=IM_COL32(190,100,65,255); };
Point3 TransformScenePoint(const NwrasMat4& m, const NwrasGeometryVec3& p) {
    return {m.value[0]*p.x+m.value[4]*p.y+m.value[8]*p.z+m.value[12],
            m.value[1]*p.x+m.value[5]*p.y+m.value[9]*p.z+m.value[13],
            m.value[2]*p.x+m.value[6]*p.y+m.value[10]*p.z+m.value[14]};
}
ImU32 SceneShade(ImU32 base,float shade) {
    return IM_COL32(static_cast<int>(((base>>IM_COL32_R_SHIFT)&255)*shade),
                    static_cast<int>(((base>>IM_COL32_G_SHIFT)&255)*shade),
                    static_cast<int>(((base>>IM_COL32_B_SHIFT)&255)*shade),255);
}
}
void DrawNwrasSceneMeshPreview(ImDrawList* draw,const NwrasScene& scene,
    const ImVec2& center,float scale,float yawRadians,float pitchRadians,
    NwrasEntityId selectedEntity) {
    if(!draw||scale<1.0f)return;
    std::vector<ScenePreviewTriangle> triangles;
    const Point3 light={-0.35f,0.78f,0.52f};
    constexpr float cameraDistance=8.0f;
    for(const auto entity:scene.MeshEntities()) {
        const auto* node=scene.Graph().Find(entity);
        const auto* renderer=scene.MeshRenderer(entity);
        if(!node||!node->enabled||!renderer||!renderer->visible)continue;
        const auto* mesh=scene.MeshAsset(renderer->mesh);
        if(!mesh)continue;
        const auto world=scene.Graph().WorldMatrix(entity);
        const ImU32 base=entity==selectedEntity?IM_COL32(242,153,91,255):IM_COL32(190,104,69,255);
        for(std::size_t i=0;i+2<mesh->indices.size();i+=3) {
            const auto ia=mesh->indices[i],ib=mesh->indices[i+1],ic=mesh->indices[i+2];
            if(ia>=mesh->vertices.size()||ib>=mesh->vertices.size()||ic>=mesh->vertices.size())continue;
            Point3 p[3]={
                Rotate(TransformScenePoint(world,mesh->vertices[ia].position),yawRadians,pitchRadians),
                Rotate(TransformScenePoint(world,mesh->vertices[ib].position),yawRadians,pitchRadians),
                Rotate(TransformScenePoint(world,mesh->vertices[ic].position),yawRadians,pitchRadians)};
            const float d[3]={cameraDistance-p[0].z,cameraDistance-p[1].z,cameraDistance-p[2].z};
            if(d[0]<=0.15f||d[1]<=0.15f||d[2]<=0.15f)continue;
            const Point3 normal=Cross(Sub(p[1],p[0]),Sub(p[2],p[0]));
            const float nl=std::sqrt(std::max(0.0001f,Dot(normal,normal)));
            const float shade=0.28f+std::max(0.0f,Dot(normal,light)/nl)*0.72f;
            ScenePreviewTriangle tri;tri.depth=(d[0]+d[1]+d[2])/3.0f;tri.color=SceneShade(base,shade);
            bool valid=true;
            for(int v=0;v<3;++v) {
                const float perspective=3.4f/d[v];
                tri.p[v]=ImVec2(center.x+p[v].x*scale*perspective,center.y-p[v].y*scale*perspective);
                if(!std::isfinite(tri.p[v].x)||!std::isfinite(tri.p[v].y))valid=false;
            }
            if(valid)triangles.push_back(tri);
        }
    }
    // Painter sorting is an interim fallback until the depth-buffer viewport stage.
    std::stable_sort(triangles.begin(),triangles.end(),[](const auto& a,const auto& b){return a.depth>b.depth;});
    for(const auto& tri:triangles) {
        draw->AddTriangleFilled(tri.p[0],tri.p[1],tri.p[2],tri.color);
        const ImU32 edge=IM_COL32(29,25,25,220);
        draw->AddLine(tri.p[0],tri.p[1],edge,1.0f);draw->AddLine(tri.p[1],tri.p[2],edge,1.0f);
        draw->AddLine(tri.p[2],tri.p[0],edge,1.0f);
    }
    if(triangles.empty())draw->AddText(ImVec2(center.x-65.0f,center.y),IM_COL32(170,177,188,255),"No visible mesh");
}
