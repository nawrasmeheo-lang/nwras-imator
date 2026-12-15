#pragma once
#include "engine_core.h"
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

struct NwrasAnimationKey {
    int frame = 1;
    NwrasCoreTransform transform{};
};

enum class NwrasInterpolation { Linear, Step };

class NwrasAnimationSystem {
public:
    bool InsertKey(NwrasEntityId entity, int frame, const NwrasCoreTransform& value);
    bool RemoveKey(NwrasEntityId entity, int frame);
    bool RemoveTrack(NwrasEntityId entity);
    bool Evaluate(NwrasEntityId entity, int frame, NwrasCoreTransform& result,
                  NwrasInterpolation interpolation = NwrasInterpolation::Linear) const;
    std::size_t KeyCount(NwrasEntityId entity) const;
    const std::vector<NwrasAnimationKey>* Keys(NwrasEntityId entity) const;
    std::vector<NwrasEntityId> AnimatedEntities() const;
    void Clear();
private:
    std::unordered_map<NwrasEntityId, std::vector<NwrasAnimationKey>> tracks_;
};
