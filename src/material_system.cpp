#include "material_system.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <fstream>
#include <string>
#include <cctype>
#include <utility>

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
bool NwrasValidateMaterial(const NwrasSurfaceMaterial& m,std::string* error){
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

bool NwrasLoadTexturePpm(const std::string& path,NwrasTexture2D& texture,std::string* error){
    std::ifstream in(path,std::ios::binary);
    if(!in){if(error)*error="Could not open texture file.";return false;}
    auto token=[&](std::string& value){
        value.clear();char ch=0;
        while(in.get(ch)){
            if(ch=='#'){std::string comment;std::getline(in,comment);continue;}
            if(!std::isspace(static_cast<unsigned char>(ch))){value.push_back(ch);break;}
        }
        while(in.get(ch)){
            if(std::isspace(static_cast<unsigned char>(ch))) {
                if(ch=='\\r'&&in.peek()=='\\n')in.get();
                break;
            }
            value.push_back(ch);
        }
        return !value.empty();
    };
    std::string magic,w,h,maxValue;
    if(!token(magic)||!token(w)||!token(h)||!token(maxValue)||(magic!="P3"&&magic!="P6")){
        if(error)*error="Texture must be a valid P3 or P6 PPM image.";
        return false;
    }
    try{
        const unsigned long width=std::stoul(w),height=std::stoul(h),maximum=std::stoul(maxValue);
        if(width==0||height==0||width>8192||height>8192||width*height>16777216ul||maximum==0||maximum>255){
            if(error)*error="PPM dimensions or channel range are unsupported.";
            return false;
        }
        NwrasTexture2D loaded;loaded.width=static_cast<std::uint32_t>(width);loaded.height=static_cast<std::uint32_t>(height);
        loaded.rgba.resize(static_cast<std::size_t>(width*height)*4);
        for(std::size_t pixel=0;pixel<static_cast<std::size_t>(width*height);++pixel){
            unsigned int rgb[3]{};
            if(magic=="P3"){
                std::string value;
                for(int channel=0;channel<3;++channel){
                    if(!token(value)){if(error)*error="PPM pixel data is truncated.";return false;}
                    rgb[channel]=static_cast<unsigned int>(std::stoul(value));
                }
            }else{
                unsigned char bytes[3];
                if(!in.read(reinterpret_cast<char*>(bytes),3)){if(error)*error="PPM pixel data is truncated.";return false;}
                for(int channel=0;channel<3;++channel)rgb[channel]=bytes[channel];
            }
            for(int channel=0;channel<3;++channel){
                if(rgb[channel]>maximum){if(error)*error="PPM channel value exceeds its declared maximum.";return false;}
                loaded.rgba[pixel*4+channel]=static_cast<std::uint8_t>((rgb[channel]*255u+maximum/2u)/maximum);
            }
            loaded.rgba[pixel*4+3]=255;
        }
        texture=std::move(loaded);return true;
    }catch(...){if(error)*error="PPM header or pixel data contains an invalid number.";return false;}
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
