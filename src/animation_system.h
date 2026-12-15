#pragma once
#include "engine_core.h"
#include <cstddef>
#include <iosfwd>
#include <string>
#include <unordered_map>
#include <vector>

struct NwrasAnimationKey {
    int frame = 1;
    NwrasCoreTransform transform{};
};

enum class NwrasInterpolation { Linear = 0, Step = 1, Smooth = 2 };

class NwrasAnimationSystem {
public:
    bool InsertKey(NwrasEntityId entity, int frame, const NwrasCoreTransform& value);
    bool RemoveKey(NwrasEntityId entity, int frame);
    bool MoveKey(NwrasEntityId entity, int fromFrame, int toFrame);
    bool SetKeyTransform(NwrasEntityId entity, int frame, const NwrasCoreTransform& value);
    bool SetInterpolation(NwrasEntityId entity, NwrasInterpolation mode);
    NwrasInterpolation Interpolation(NwrasEntityId entity) const;
    bool RemoveTrack(NwrasEntityId entity);
    bool Evaluate(NwrasEntityId entity, int frame, NwrasCoreTransform& result) const;
    bool Evaluate(NwrasEntityId entity, int frame, NwrasCoreTransform& result,
                  NwrasInterpolation interpolation) const;
    std::size_t KeyCount(NwrasEntityId entity) const;
    const std::vector<NwrasAnimationKey>* Keys(NwrasEntityId entity) const;
    std::vector<NwrasEntityId> AnimatedEntities() const;
    bool Serialize(std::ostream& output) const;
    bool Deserialize(std::istream& input);
    void Clear();
private:
    std::unordered_map<NwrasEntityId, std::vector<NwrasAnimationKey>> tracks_;
    std::unordered_map<NwrasEntityId, NwrasInterpolation> interpolation_;
};
