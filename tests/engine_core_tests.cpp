#include "engine_core.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <limits>

int main() {
    {
        NwrasSceneGraph graph;
        const auto root=graph.CreateNode("World");
        const auto actor=graph.CreateNode("Actor",root);
        assert(root!=NWrasInvalidEntity && actor!=NWrasInvalidEntity && graph.Size()==2);
        NwrasCoreTransform t; t.position={2.0f,3.0f,4.0f};
        assert(graph.SetLocalTransform(actor,t));
        const auto world=graph.WorldMatrix(actor);
        assert(std::fabs(world.value[12]-2.0f)<1e-5f);
        assert(std::fabs(world.value[13]-3.0f)<1e-5f);
        assert(graph.SetParent(actor,NWrasInvalidEntity));
        assert(!graph.SetParent(root,actor)); // no cycles
        assert(graph.DestroyNode(root));
        assert(graph.Size()==1);
        assert(graph.Find(actor)!=nullptr);
    }
    {
        NwrasSceneGraph graph;
        const auto root=graph.CreateNode("Root");
        const auto child=graph.CreateNode("Child",root);
        const auto leaf=graph.CreateNode("Leaf",child);
        assert(graph.DestroyNode(root));
        assert(graph.Size()==0 && !graph.Find(leaf));
    }
    {
        NwrasSceneGraph graph;
        const auto id=graph.CreateNode("Invalid transform");
        NwrasCoreTransform t;
        t.position.x=std::numeric_limits<float>::infinity();
        assert(!graph.SetLocalTransform(id,t));
        assert(!graph.SetEnabled(99,false));
    }
    {
        NwrasEngineClock clock;
        const auto normal=clock.Advance(1.0/30.0);
        assert(normal.fixedSteps==2);
        assert(normal.interpolationAlpha>=0.0 && normal.interpolationAlpha<1.0);
        clock.Reset();
        const auto hitch=clock.Advance(2.0);
        assert(hitch.fixedSteps<=8);
        assert(hitch.droppedSeconds>1.0);
    }
    {
        const auto q=NwrasQuaternion::FromEulerDegrees({0.0f,90.0f,0.0f});
        const float length=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
        assert(std::fabs(length-1.0f)<1e-5f);
    }
    std::cout << "Engine core tests passed.\n";
    return 0;
}
