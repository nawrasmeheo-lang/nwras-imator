#pragma once

#include "scene_model.h"

#include <cstdint>

// First playable-runtime layer. The player origin is its center; the ground is y=0.
// Collision is currently a ground-plane controller, not a general rigid-body solver.
struct NwrasGameInput {
    float moveX = 0.0f; // left/right
    float moveZ = 0.0f; // forward/back
    bool jumpPressed = false;
};

struct NwrasGameControllerSettings {
    float moveSpeed = 5.0f;
    float jumpSpeed = 5.5f;
    float gravity = 18.0f;
    float playerHalfHeight = 0.9f;
    float cameraFollowSpeed = 8.0f;
    NwrasCoreVec3 cameraOffset{0.0f, 3.0f, 7.0f};
};

struct NwrasGameRuntimeState {
    bool running = false;
    bool grounded = false;
    float verticalVelocity = 0.0f;
    std::uint64_t simulationSteps = 0;
};

class NwrasGameRuntime {
public:
    explicit NwrasGameRuntime(const NwrasGameControllerSettings& settings = {});

    bool Start(NwrasScene& scene, NwrasEntityId player, NwrasEntityId camera);
    void Stop();
    bool Step(const NwrasGameInput& input, float deltaSeconds);

    const NwrasGameRuntimeState& State() const { return state_; }
    const NwrasGameControllerSettings& Settings() const { return settings_; }
    bool SetSettings(const NwrasGameControllerSettings& settings);

private:
    void FixedUpdate(const NwrasGameInput& input, float step);

    NwrasGameControllerSettings settings_{};
    NwrasGameRuntimeState state_{};
    NwrasScene* scene_ = nullptr;
    NwrasEntityId player_ = NWrasInvalidEntity;
    NwrasEntityId camera_ = NWrasInvalidEntity;
    float accumulator_ = 0.0f;
    bool jumpQueued_ = false;
};
