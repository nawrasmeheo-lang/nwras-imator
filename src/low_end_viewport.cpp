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
