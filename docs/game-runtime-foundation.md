# Game Runtime Foundation

NWras now includes the first renderer-independent playable-runtime layer.

## Included

- A fixed 60 Hz character-controller simulation with bounded catch-up work.
- Normalized horizontal movement input.
- Jump impulse, gravity, and ground-plane landing.
- A configurable player half-height and movement settings.
- A smoothed follow camera that updates an existing scene camera.
- A small automated test target covering movement, jumping, landing, camera follow, settings validation, and stop behavior.

## API

Include `game_runtime.h`, create an `NwrasGameRuntime`, and call `Start(scene, playerEntity, cameraEntity)`. During play, pass input and frame delta to `Step`. Call `Stop` to leave runtime mode.

The player entity origin is treated as the center of the character. The ground plane is at world/local Y=0 and the controller keeps the player's center at or above `playerHalfHeight`.

## Current limitations

This is deliberately the first playable slice, not a complete physics engine. It currently has no arbitrary collider shapes, wall/platform collision, rigid-body dynamics, slopes, stairs, animation controller, audio, scripting VM, save/build pipeline, or renderer integration. The follow camera position is smoothed, but camera look-at rotation is not yet calculated. Input is supplied through the runtime API; GLFW key mapping and editor Play/Stop controls are the next integration step.

The runtime is designed to share NWras's existing scene graph and scene model with the movie-making workflow. It does not require Vulkan or a third-party physics engine.
