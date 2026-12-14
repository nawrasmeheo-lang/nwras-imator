#include "engine_core.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kPi = 3.14159265358979323846f;
bool Finite(float v) { return std::isfinite(v); }
bool Valid(const NwrasCoreTransform& t) {
    return Finite(t.position.x) && Finite(t.position.y) && Finite(t.position.z) &&
           Finite(t.rotation.x) && Finite(t.rotation.y) && Finite(t.rotation.z) && Finite(t.rotation.w) &&
           Finite(t.scale.x) && Finite(t.scale.y) && Finite(t.scale.z);
}
NwrasQuaternion Normalize(NwrasQuaternion q) {
    const float len = std::sqrt(q.x*q.x + q.y*q.y + q.z*q.z + q.w*q.w);
    if (len <= 1.0e-8f) return {};
    q.x /= len; q.y /= len; q.z /= len; q.w /= len;
    return q;
}
NwrasQuaternion Multiply(NwrasQuaternion a, NwrasQuaternion b) {
    return {
        a.w*b.x + a.x*b.w + a.y*b.z - a.z*b.y,
        a.w*b.y - a.x*b.z + a.y*b.w + a.z*b.x,
        a.w*b.z + a.x*b.y - a.y*b.x + a.z*b.w,
        a.w*b.w - a.x*b.x - a.y*b.y - a.z*b.z
    };
}
NwrasMat4 Multiply(const NwrasMat4& a, const NwrasMat4& b) {
    NwrasMat4 out{};
    for (int col=0; col<4; ++col)
        for (int row=0; row<4; ++row)
            for (int k=0; k<4; ++k)
                out.value[col*4+row] += a.value[k*4+row] * b.value[col*4+k];
    return out;
}
NwrasMat4 LocalMatrix(const NwrasCoreTransform& t) {
    const NwrasQuaternion q = Normalize(t.rotation);
    const float xx=q.x*q.x, yy=q.y*q.y, zz=q.z*q.z;
    const float xy=q.x*q.y, xz=q.x*q.z, yz=q.y*q.z;
    const float wx=q.w*q.x, wy=q.w*q.y, wz=q.w*q.z;
    NwrasMat4 m = NwrasMat4::Identity();
    m.value[0] = (1-2*(yy+zz))*t.scale.x;
    m.value[1] = (2*(xy+wz))*t.scale.x;
    m.value[2] = (2*(xz-wy))*t.scale.x;
    m.value[4] = (2*(xy-wz))*t.scale.y;
    m.value[5] = (1-2*(xx+zz))*t.scale.y;
    m.value[6] = (2*(yz+wx))*t.scale.y;
    m.value[8] = (2*(xz+wy))*t.scale.z;
    m.value[9] = (2*(yz-wx))*t.scale.z;
    m.value[10] = (1-2*(xx+yy))*t.scale.z;
    m.value[12] = t.position.x;
    m.value[13] = t.position.y;
    m.value[14] = t.position.z;
    return m;
}
}

NwrasQuaternion NwrasQuaternion::FromEulerDegrees(const NwrasCoreVec3& degrees) {
    const float hx=degrees.x*kPi/360.0f, hy=degrees.y*kPi/360.0f, hz=degrees.z*kPi/360.0f;
    const NwrasQuaternion qx{std::sin(hx),0,0,std::cos(hx)};
    const NwrasQuaternion qy{0,std::sin(hy),0,std::cos(hy)};
    const NwrasQuaternion qz{0,0,std::sin(hz),std::cos(hz)};
    return Normalize(Multiply(Multiply(qz,qy),qx));
}

NwrasMat4 NwrasMat4::Identity() {
    NwrasMat4 m{};
    m.value[0]=m.value[5]=m.value[10]=m.value[15]=1.0f;
    return m;
}

NwrasEntityId NwrasSceneGraph::CreateNode(const std::string& name, NwrasEntityId parent) {
    if (parent != NWrasInvalidEntity && nodes_.find(parent)==nodes_.end()) return NWrasInvalidEntity;
    if (nextId_ == NWrasInvalidEntity) return NWrasInvalidEntity;
    const NwrasEntityId id = nextId_++;
    NwrasSceneNode node;
    node.id=id; node.parent=parent; node.name=name.empty() ? "Object" : name;
    nodes_.emplace(id, std::move(node));
    return id;
}

bool NwrasSceneGraph::DestroyNode(NwrasEntityId id) {
    if (!Find(id)) return false;
    std::vector<NwrasEntityId> pending{id};
    for (std::size_t i=0; i<pending.size(); ++i) {
        for (const auto& pair : nodes_)
            if (pair.second.parent == pending[i]) pending.push_back(pair.first);
    }
    for (NwrasEntityId child : pending) nodes_.erase(child);
    return true;
}

bool NwrasSceneGraph::SetParent(NwrasEntityId id, NwrasEntityId parent) {
    auto it=nodes_.find(id);
    if (it==nodes_.end() || id==parent) return false;
    if (parent!=NWrasInvalidEntity && nodes_.find(parent)==nodes_.end()) return false;
    for (NwrasEntityId cursor=parent; cursor!=NWrasInvalidEntity;) {
        if (cursor==id) return false;
        const auto p=nodes_.find(cursor);
        if (p==nodes_.end()) break;
        cursor=p->second.parent;
    }
    it->second.parent=parent;
    return true;
}

bool NwrasSceneGraph::SetLocalTransform(NwrasEntityId id, const NwrasCoreTransform& transform) {
    auto it=nodes_.find(id);
    if (it==nodes_.end() || !Valid(transform)) return false;
    it->second.local=transform;
    it->second.local.rotation=Normalize(transform.rotation);
    return true;
}

bool NwrasSceneGraph::SetEnabled(NwrasEntityId id, bool enabled) {
    auto it=nodes_.find(id);
    if (it==nodes_.end()) return false;
    it->second.enabled=enabled;
    return true;
}

NwrasSceneNode* NwrasSceneGraph::Find(NwrasEntityId id) {
    auto it=nodes_.find(id); return it==nodes_.end() ? nullptr : &it->second;
}
const NwrasSceneNode* NwrasSceneGraph::Find(NwrasEntityId id) const {
    auto it=nodes_.find(id); return it==nodes_.end() ? nullptr : &it->second;
}

NwrasMat4 NwrasSceneGraph::WorldMatrix(NwrasEntityId id) const {
    const NwrasSceneNode* node=Find(id);
    if (!node) return NwrasMat4::Identity();
    NwrasMat4 local=LocalMatrix(node->local);
    if (node->parent==NWrasInvalidEntity) return local;
    return Multiply(WorldMatrix(node->parent),local);
}

std::vector<NwrasEntityId> NwrasSceneGraph::ChildrenOf(NwrasEntityId parent) const {
    std::vector<NwrasEntityId> result;
    for (const auto& pair : nodes_) if (pair.second.parent==parent) result.push_back(pair.first);
    std::sort(result.begin(),result.end());
    return result;
}
void NwrasSceneGraph::Clear() { nodes_.clear(); nextId_=1; }

NwrasEngineClock::NwrasEngineClock(double fixedStep, double maxFrameDelta, std::uint32_t maxCatchUpSteps)
    : fixedStep_(fixedStep>0.0 ? fixedStep : 1.0/60.0),
      maxFrameDelta_(maxFrameDelta>0.0 ? maxFrameDelta : 0.25),
      maxCatchUpSteps_(std::max<std::uint32_t>(1,maxCatchUpSteps)) {}

NwrasFrameStep NwrasEngineClock::Advance(double frameDeltaSeconds) {
    NwrasFrameStep result;
    if (!std::isfinite(frameDeltaSeconds) || frameDeltaSeconds<0.0) frameDeltaSeconds=0.0;
    result.deltaSeconds=std::min(frameDeltaSeconds,maxFrameDelta_);
    result.droppedSeconds=frameDeltaSeconds-result.deltaSeconds;
    accumulator_+=result.deltaSeconds;
    while (accumulator_>=fixedStep_ && result.fixedSteps<maxCatchUpSteps_) {
        accumulator_-=fixedStep_;
        ++result.fixedSteps;
    }
    if (accumulator_>=fixedStep_) {
        const double retained=std::fmod(accumulator_,fixedStep_);
        result.droppedSeconds+=accumulator_-retained;
        accumulator_=retained;
    }
    result.interpolationAlpha=accumulator_/fixedStep_;
    return result;
}
void NwrasEngineClock::Reset() { accumulator_=0.0; }
