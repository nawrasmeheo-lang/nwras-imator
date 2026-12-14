#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

// Small renderer-independent runtime foundation. Matrices are column-major.
using NwrasEntityId = std::uint32_t;
constexpr NwrasEntityId NWrasInvalidEntity = 0;

struct NwrasCoreVec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

struct NwrasQuaternion {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
    static NwrasQuaternion FromEulerDegrees(const NwrasCoreVec3& degrees);
};

struct NwrasCoreTransform {
    NwrasCoreVec3 position{};
    NwrasQuaternion rotation{};
    NwrasCoreVec3 scale{1.0f, 1.0f, 1.0f};
};

struct NwrasMat4 {
    float value[16]{};
    static NwrasMat4 Identity();
};

struct NwrasSceneNode {
    NwrasEntityId id = NWrasInvalidEntity;
    NwrasEntityId parent = NWrasInvalidEntity;
    std::string name = "Object";
    NwrasCoreTransform local{};
    bool enabled = true;
};

class NwrasSceneGraph {
public:
    NwrasEntityId CreateNode(const std::string& name,
                             NwrasEntityId parent = NWrasInvalidEntity);
    bool DestroyNode(NwrasEntityId id); // Removes the node and all descendants.
    bool SetParent(NwrasEntityId id, NwrasEntityId parent);
    bool SetLocalTransform(NwrasEntityId id, const NwrasCoreTransform& transform);
    bool SetEnabled(NwrasEntityId id, bool enabled);

    NwrasSceneNode* Find(NwrasEntityId id);
    const NwrasSceneNode* Find(NwrasEntityId id) const;
    NwrasMat4 WorldMatrix(NwrasEntityId id) const;
    std::vector<NwrasEntityId> ChildrenOf(NwrasEntityId parent) const;
    std::size_t Size() const { return nodes_.size(); }
    void Clear();

private:
    NwrasEntityId nextId_ = 1;
    std::unordered_map<NwrasEntityId, NwrasSceneNode> nodes_;
};

struct NwrasFrameStep {
    double deltaSeconds = 0.0;
    std::uint32_t fixedSteps = 0;
    double interpolationAlpha = 0.0;
    double droppedSeconds = 0.0;
};

// Fixed-step clock with bounded catch-up for low-end systems.
class NwrasEngineClock {
public:
    explicit NwrasEngineClock(double fixedStep = 1.0 / 60.0,
                              double maxFrameDelta = 0.25,
                              std::uint32_t maxCatchUpSteps = 8);
    NwrasFrameStep Advance(double frameDeltaSeconds);
    void Reset();
    double FixedStep() const { return fixedStep_; }

private:
    double fixedStep_;
    double maxFrameDelta_;
    std::uint32_t maxCatchUpSteps_;
    double accumulator_ = 0.0;
};
