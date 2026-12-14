#include "material_system.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <fstream>
#include <cstdio>
#include <limits>
int main(){
    auto texture=NwrasCreateCheckerTexture(16,16,2);
    assert(NwrasValidateTexture(texture));
    const auto a=NwrasSampleTexture(texture,0.1f,0.1f);
    const auto b=NwrasSampleTexture(texture,0.6f,0.1f);
    assert(std::fabs(a.r-b.r)>0.2f);
    assert(std::fabs(NwrasSampleTexture(texture,1.1f,0.1f).r-a.r)<0.02f);
    {
        const char* path="nwras_material_test.ppm";
        {std::ofstream file(path);file<<"P3\n2 1\n255\n255 0 0 0 255 0\n";}
        NwrasTexture2D loaded;std::string error;
        assert(NwrasLoadTexturePpm(path,loaded,&error));
        assert(loaded.width==2&&loaded.height==1&&NwrasValidateTexture(loaded));
        assert(loaded.rgba[0]==255&&loaded.rgba[1]==0&&loaded.rgba[4]==0&&loaded.rgba[5]==255);
        std::remove(path);
    }
    NwrasSurfaceMaterial material;assert(NwrasValidateMaterial(material));
    material.roughness=std::numeric_limits<float>::quiet_NaN();
    assert(!NwrasValidateMaterial(material));
    texture.rgba.pop_back();assert(!NwrasValidateTexture(texture));
    std::cout<<"Material system tests passed.\n";
}
