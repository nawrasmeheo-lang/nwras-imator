#include "material_system.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
bool Finite(float v){return std::isfinite(v);}
std::uint8_t ToByte(float v){return static_cast<std::uint8_t>(std::max(0.0f,std::min(1.0f,v))*255.0f+0.5f);}
}
bool NwrasValidateTexture(const NwrasTexture2D& t,std::string* error){
    const std::uint64_t count=static_cast<std::uint64_t>(t.width)*t.height;
    if(t.width==0||t.height==0||t.width>8192||t.height>8192||count>16777216u||
       count*4u!=t.rgba.size()){
        if(error)*error="Texture dimensions or RGBA byte count are invalid.";
        return false;
    }
    return true;
}
bool NwrasValidateMaterial(const NwrasMaterial& m,std::string* error){
    const auto& c=m.baseColor;
    if(!Finite(c.r)||!Finite(c.g)||!Finite(c.b)||!Finite(c.a)||
       c.r<0||c.r>1||c.g<0||c.g>1||c.b<0||c.b>1||c.a<0||c.a>1||
       !Finite(m.roughness)||m.roughness<0||m.roughness>1||
       !Finite(m.metallic)||m.metallic<0||m.metallic>1){
        if(error)*error="Material color, roughness, or metallic value is outside its valid range.";
        return false;
    }
    return true;
}
NwrasColor4 NwrasSampleTexture(const NwrasTexture2D& t,float u,float v){
    if(!NwrasValidateTexture(t)||!Finite(u)||!Finite(v))return {};
    u=u-std::floor(u);v=v-std::floor(v);
    const float x=u*static_cast<float>(t.width-1),y=(1.0f-v)*static_cast<float>(t.height-1);
    const std::uint32_t x0=static_cast<std::uint32_t>(x),y0=static_cast<std::uint32_t>(y);
    const std::uint32_t x1=std::min(x0+1,t.width-1),y1=std::min(y0+1,t.height-1);
    const float tx=x-x0,ty=y-y0;
    auto channel=[&](std::uint32_t px,std::uint32_t py,int c){
        return static_cast<float>(t.rgba[(static_cast<std::size_t>(py)*t.width+px)*4+c])/255.0f;
    };
    float out[4]{};
    for(int c=0;c<4;++c){
        const float a=channel(x0,y0,c)*(1-tx)+channel(x1,y0,c)*tx;
        const float b=channel(x0,y1,c)*(1-tx)+channel(x1,y1,c)*tx;
        out[c]=a*(1-ty)+b*ty;
    }
    return {out[0],out[1],out[2],out[3]};
}
NwrasTexture2D NwrasCreateCheckerTexture(std::uint32_t width,std::uint32_t height,
    std::uint32_t cells,NwrasColor4 a,NwrasColor4 b){
    NwrasTexture2D t;
    if(width==0||height==0||width>8192||height>8192||cells==0||
       static_cast<std::uint64_t>(width)*height>16777216u)return t;
    t.width=width;t.height=height;t.rgba.resize(static_cast<std::size_t>(width)*height*4);
    const std::uint8_t colors[2][4]={{ToByte(a.r),ToByte(a.g),ToByte(a.b),ToByte(a.a)},
                                      {ToByte(b.r),ToByte(b.g),ToByte(b.b),ToByte(b.a)}};
    for(std::uint32_t y=0;y<height;++y)for(std::uint32_t x=0;x<width;++x){
        const std::uint32_t cx=(x*cells)/width,cy=(y*cells)/height;
        const auto& color=colors[(cx+cy)&1u];
        const std::size_t i=(static_cast<std::size_t>(y)*width+x)*4;
        for(int c=0;c<4;++c)t.rgba[i+c]=color[c];
    }
    return t;
}
