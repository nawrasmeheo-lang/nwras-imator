#pragma once

#include <cstdint>
#include <string>
#include <vector>

using NwrasTextureId = std::uint32_t;
using NwrasMaterialId = std::uint32_t;
constexpr NwrasTextureId NWrasInvalidTexture = 0;
constexpr NwrasMaterialId NWrasInvalidMaterial = 0;

struct NwrasColor4 {
    float r=1.0f, g=1.0f, b=1.0f, a=1.0f;
};
struct NwrasTexture2D {
    std::uint32_t width=0, height=0;
    std::vector<std::uint8_t> rgba;
};
struct NwrasSurfaceMaterial {
    std::string name="Material";
    NwrasColor4 baseColor{};
    NwrasTextureId baseColorTexture=NWrasInvalidTexture;
    float roughness=0.7f;
    float metallic=0.0f;
};
bool NwrasValidateTexture(const NwrasTexture2D& texture,std::string* error=nullptr);
bool NwrasValidateMaterial(const NwrasSurfaceMaterial& material,std::string* error=nullptr);
bool NwrasLoadTexturePpm(const std::string& path,NwrasTexture2D& texture,std::string* error=nullptr);
NwrasColor4 NwrasSampleTexture(const NwrasTexture2D& texture,float u,float v);
NwrasTexture2D NwrasCreateCheckerTexture(std::uint32_t width=64,std::uint32_t height=64,
    std::uint32_t cells=8,NwrasColor4 a={0.82f,0.82f,0.82f,1.0f},
    NwrasColor4 b={0.16f,0.18f,0.21f,1.0f});
