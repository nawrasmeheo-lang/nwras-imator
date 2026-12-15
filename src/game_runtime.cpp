#include "game_runtime.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr float kFixedStep = 1.0f / 60.0f;
constexpr float kMaxFrameDelta = 0.25f;
constexpr int kMaxCatchUpSteps = 8;

bool Finite(float value) { return std::isfinite(value); }
bool ValidSettings(const NwrasGameControllerSettings& s) {
    return Finite(s.moveSpeed) && s.moveSpeed >= 0.0f &&
           Finite(s.jumpSpeed) && s.jumpSpeed >= 0.0f &&
           Finite(s.gravity) && s.gravity >= 0.0f &&
           Finite(s.playerHalfHeight) && s.playerHalfHeight > 0.0f &&
           Finite(s.cameraFollowSpeed) && s.cameraFollowSpeed >= 0.0f &&
           Finite(s.cameraOffset.x) && Finite(s.cameraOffset.y) && Finite(s.cameraOffset.z);
}
}

NwrasGameRuntime::NwrasGameRuntime(const NwrasGameControllerSettings& settings) {
    SetSettings(settings);
}

bool NwrasGameRuntime::SetSettings(const NwrasGameControllerSettings& settings) {
    if (!ValidSettings(settings)) return false;
    settings_ = settings;
    return true;
}

bool NwrasGameRuntime::Start(NwrasScene& scene, NwrasEntityId player, NwrasEntityId camera) {
    if (!scene.Graph().Find(player) || !scene.Graph().Find(camera) || player == camera)
        return false;
    scene_ = &scene;
    player_ = player;
    camera_ = camera;
    accumulator_ = 0.0f;
    jumpQueued_ = false;
    state_ = {};
    state_.running = true;

    auto* playerNode = scene_->Graph().Find(player_);
    if (playerNode) {
        const float floorCenter = settings_.playerHalfHeight;
        if (playerNode->local.position.y < floorCenter) {
            playerNode->local.position.y = floorCenter;
            scene_->SetEntityTransform(player_, playerNode->local);
            state_.grounded = true;
        }
    }
    return true;
}

void NwrasGameRuntime::Stop() {
    state_ = {};
    scene_ = nullptr;
    player_ = NWrasInvalidEntity;
    camera_ = NWrasInvalidEntity;
    accumulator_ = 0.0f;
    jumpQueued_ = false;
}

bool NwrasGameRuntime::Step(const NwrasGameInput& input, float deltaSeconds) {
    if (!state_.running || !scene_ || !Finite(deltaSeconds) || deltaSeconds < 0.0f)
        return false;
    if (!scene_->Graph().Find(player_) || !scene_->Graph().Find(camera_)) {
        Stop();
        return false;
    }

    jumpQueued_ = jumpQueued_ || input.jumpPressed;
    accumulator_ += std::min(deltaSeconds, kMaxFrameDelta);
    int steps = 0;
    while (accumulator_ >= kFixedStep && steps < kMaxCatchUpSteps) {
        FixedUpdate(input, kFixedStep);
        accumulator_ -= kFixedStep;
        ++steps;
        ++state_.simulationSteps;
    }
    if (steps == kMaxCatchUpSteps && accumulator_ >= kFixedStep)
        accumulator_ = std::fmod(accumulator_, kFixedStep);
    return true;
}

void NwrasGameRuntime::FixedUpdate(const NwrasGameInput& input, float step) {
    auto* playerNode = scene_->Graph().Find(player_);
    auto* cameraNode = scene_->Graph().Find(camera_);
    if (!playerNode || !cameraNode) return;

    float x = Finite(input.moveX) ? input.moveX : 0.0f;
    float z = Finite(input.moveZ) ? input.moveZ : 0.0f;
    const float magnitude = std::sqrt(x*x + z*z);
    if (magnitude > 1.0f) { x /= magnitude; z /= magnitude; }

    NwrasCoreTransform playerTransform = playerNode->local;
    playerTransform.position.x += x * settings_.moveSpeed * step;
    playerTransform.position.z += z * settings_.moveSpeed * step;

    if (state_.grounded && jumpQueued_) {
        state_.verticalVelocity = settings_.jumpSpeed;
        state_.grounded = false;
    }
    jumpQueued_ = false;

    state_.verticalVelocity -= settings_.gravity * step;
    playerTransform.position.y += state_.verticalVelocity * step;
    const float floorCenter = settings_.playerHalfHeight;
    if (playerTransform.position.y <= floorCenter) {
        playerTransform.position.y = floorCenter;
        state_.verticalVelocity = 0.0f;
        state_.grounded = true;
    } else {
        state_.grounded = false;
    }
    scene_->SetEntityTransform(player_, playerTransform);

    const float blend = 1.0f - std::exp(-settings_.cameraFollowSpeed * step);
    NwrasCoreTransform cameraTransform = cameraNode->local;
    const NwrasCoreVec3 target{
        playerTransform.position.x + settings_.cameraOffset.x,
        playerTransform.position.y + settings_.cameraOffset.y,
        playerTransform.position.z + settings_.cameraOffset.z
    };
    cameraTransform.position.x += (target.x - cameraTransform.position.x) * blend;
    cameraTransform.position.y += (target.y - cameraTransform.position.y) * blend;
    cameraTransform.position.z += (target.z - cameraTransform.position.z) * blend;
    scene_->SetEntityTransform(camera_, cameraTransform);
}
