#include "material_system.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>
int main(){
    auto texture=NwrasCreateCheckerTexture(16,16,2);
    assert(NwrasValidateTexture(texture));
    const auto a=NwrasSampleTexture(texture,0.1f,0.1f);
    const auto b=NwrasSampleTexture(texture,0.6f,0.1f);
    assert(std::fabs(a.r-b.r)>0.2f);
    assert(std::fabs(NwrasSampleTexture(texture,1.1f,0.1f).r-a.r)<0.02f);
    NwrasMaterial material;assert(NwrasValidateMaterial(material));
    material.roughness=std::numeric_limits<float>::quiet_NaN();
    assert(!NwrasValidateMaterial(material));
    texture.rgba.pop_back();assert(!NwrasValidateTexture(texture));
    std::cout<<"Material system tests passed.\n";
}
