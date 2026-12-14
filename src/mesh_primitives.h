#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct NwrasGeometryVec2 { float x=0.0f, y=0.0f; };
struct NwrasGeometryVec3 { float x=0.0f, y=0.0f, z=0.0f; };

struct NwrasGeometryVertex {
    NwrasGeometryVec3 position;
    NwrasGeometryVec3 normal;
    NwrasGeometryVec2 uv;
};

struct NwrasBounds3 {
    NwrasGeometryVec3 minimum{};
    NwrasGeometryVec3 maximum{};
    bool valid=false;
};

struct NwrasMeshData {
    std::string name;
    std::vector<NwrasGeometryVertex> vertices;
    std::vector<std::uint32_t> indices;
    NwrasBounds3 bounds;
};

struct NwrasGeometryResult {
    bool success=false;
    std::string error;
    NwrasMeshData mesh;
};

// Dependency-free primitive generation. Triangle winding is counter-clockwise.
NwrasGeometryResult NwrasCreateCube(float size=2.0f);
NwrasGeometryResult NwrasCreatePlane(float width=2.0f, float depth=2.0f,
                                     std::uint32_t subdivisions=1);
NwrasGeometryResult NwrasCreateUvSphere(float radius=1.0f,
                                        std::uint32_t rings=16,
                                        std::uint32_t segments=24);
bool NwrasValidateMesh(const NwrasMeshData& mesh, std::string* error=nullptr);
void NwrasCalculateBounds(NwrasMeshData& mesh);
