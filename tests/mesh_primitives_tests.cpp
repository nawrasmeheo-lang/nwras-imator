#include "mesh_primitives.h"
#include <cassert>
#include <cmath>
#include <iostream>

int main() {
    auto cube=NwrasCreateCube(2.0f);
    assert(cube.success && cube.mesh.vertices.size()==24 && cube.mesh.indices.size()==36);
    assert(cube.mesh.bounds.valid && std::fabs(cube.mesh.bounds.minimum.x+1.0f)<1e-5f);
    auto plane=NwrasCreatePlane(4.0f,6.0f,4);
    assert(plane.success && plane.mesh.vertices.size()==25 && plane.mesh.indices.size()==96);
    auto sphere=NwrasCreateUvSphere(1.5f,12,20);
    assert(sphere.success && sphere.mesh.vertices.size()==273 && sphere.mesh.indices.size()==1440);
    assert(!NwrasCreateCube(-1.0f).success);
    assert(!NwrasCreatePlane(1.0f,1.0f,0).success);
    assert(!NwrasCreateUvSphere(1.0f,1,8).success);
    NwrasMeshData invalid;
    invalid.vertices.push_back({});
    invalid.indices={0,1,2};
    assert(!NwrasValidateMesh(invalid));
    std::cout<<"Mesh primitive tests passed.\n";
}
