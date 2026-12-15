#include "game_runtime.h"

#include <cassert>
#include <cmath>
#include <iostream>

namespace {
bool Near(float a, float b, float epsilon = 0.001f) {
    return std::fabs(a - b) <= epsilon;
}
}

int main() {
    NwrasScene scene;
    const auto player = scene.CreateEntity("Player");
    const auto camera = scene.CreateEntity("Game Camera");
    assert(player != NWrasInvalidEntity && camera != NWrasInvalidEntity);

    NwrasGameRuntime runtime;
    assert(runtime.Start(scene, player, camera));
    assert(runtime.State().running);
    assert(runtime.State().grounded);

    NwrasGameInput move;
    move.moveX = 1.0f;
    assert(runtime.Step(move, 1.0f / 30.0f));
    const auto* moved = scene.Graph().Find(player);
    assert(moved && moved->local.position.x > 0.0f);
    assert(Near(moved->local.position.y, 0.9f));

    NwrasGameInput jump;
    jump.jumpPressed = true;
    assert(runtime.Step(jump, 1.0f / 60.0f));
    assert(!runtime.State().grounded);
    const float jumpedY = scene.Graph().Find(player)->local.position.y;
    assert(jumpedY > 0.9f);

    for (int i = 0; i < 180; ++i)
        assert(runtime.Step({}, 1.0f / 60.0f));
    const auto* landed = scene.Graph().Find(player);
    assert(landed && Near(landed->local.position.y, 0.9f));
    assert(runtime.State().grounded);
    assert(runtime.State().simulationSteps > 180);

    const auto* followed = scene.Graph().Find(camera);
    assert(followed && followed->local.position.x > 0.0f);
    assert(followed->local.position.y > 0.9f);

    assert(!runtime.SetSettings({-1.0f, 5.0f, 18.0f, 0.9f, 8.0f, {0,3,7}}));
    runtime.Stop();
    assert(!runtime.State().running);
    assert(!runtime.Step({}, 1.0f / 60.0f));

    std::cout << "Game runtime tests passed\n";
    return 0;
}
