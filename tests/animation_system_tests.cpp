#include "animation_system.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <sstream>
int main(){
 NwrasAnimationSystem animation;NwrasCoreTransform a,b,out;
 a.position={0,0,0};a.scale={1,1,1};a.rotation={0,0,0,1};
 b.position={10,4,-2};b.scale={3,5,7};b.rotation=NwrasQuaternion::FromEulerDegrees({0,90,0});
 assert(animation.InsertKey(7,1,a));assert(animation.InsertKey(7,11,b));assert(animation.KeyCount(7)==2);
 assert(animation.Evaluate(7,6,out));assert(std::fabs(out.position.x-5)<0.001f);assert(std::fabs(out.position.y-2)<0.001f);assert(std::fabs(out.scale.x-2)<0.001f);
 assert(animation.Evaluate(7,6,out,NwrasInterpolation::Step));assert(out.position.x==0);
 assert(animation.Evaluate(7,20,out));assert(out.position.x==10);
 assert(animation.InsertKey(7,11,a));assert(animation.KeyCount(7)==2);assert(animation.RemoveKey(7,1));assert(animation.KeyCount(7)==1);
 assert(!animation.InsertKey(0,1,a));assert(!animation.InsertKey(7,0,a));assert(!animation.Evaluate(99,2,out));
 assert(animation.SetInterpolation(7,NwrasInterpolation::Step));
 assert(animation.Interpolation(7)==NwrasInterpolation::Step);\n assert(!animation.SetInterpolation(7,static_cast<NwrasInterpolation>(99)));
 assert(animation.MoveKey(7,11,20));assert(animation.Keys(7)->back().frame==20);
 assert(!animation.MoveKey(7,20,20));
 std::stringstream saved;assert(animation.Serialize(saved));
 NwrasAnimationSystem restored;assert(restored.Deserialize(saved));
 assert(restored.KeyCount(7)==1);assert(restored.Interpolation(7)==NwrasInterpolation::Step);
 assert(restored.Evaluate(7,20,out));assert(std::fabs(out.position.x-0)<0.001f);
 std::stringstream corrupt("NOT_ANIMATION 1 0");assert(!restored.Deserialize(corrupt));assert(restored.KeyCount(7)==1);
 NwrasCoreTransform low,high,mid;
 low.position={0,0,0};high.position={10,0,0};
 assert(animation.InsertKey(8,1,low));assert(animation.InsertKey(8,11,high));
 assert(animation.SetInterpolation(8,NwrasInterpolation::Smooth));
 assert(animation.Evaluate(8,3,mid));assert(std::fabs(mid.position.x-1.04f)<0.01f);
 std::stringstream smoothFile;assert(animation.Serialize(smoothFile));
 NwrasAnimationSystem smoothRestored;assert(smoothRestored.Deserialize(smoothFile));
 assert(smoothRestored.Interpolation(8)==NwrasInterpolation::Smooth);
 assert(smoothRestored.Evaluate(8,3,mid));assert(std::fabs(mid.position.x-1.04f)<0.01f);
 assert(animation.RemoveTrack(7));assert(animation.RemoveTrack(8));assert(animation.AnimatedEntities().empty());
 std::cout<<"Animation system tests passed\n";
}
