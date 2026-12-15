# Native Keyframe Animation

NWras now has a native, renderer-independent transform animation system.

## Features

- Per-entity transform tracks.
- Insert or replace a keyframe at an integer frame.
- Remove a key at a frame or remove a complete track.
- Linear interpolation for position and scale.
- Quaternion spherical interpolation (SLERP) for rotation.
- Step interpolation option for hold-style animation.
- Ordered key storage and deterministic evaluation.
- Editor controls in Object Properties to insert/delete a key at the current frame.
- Timeline displays the selected object's real keyframes instead of placeholder diamonds.
- Timeline Play evaluates animation at 24 frames per second; the current scene transform is updated from the animation tracks.

## Workflow

1. Select an object in the Outliner.
2. At frame 1, position/rotate/scale it and press **Insert Keyframe at Current Frame** in Properties.
3. Move to another frame and change its transform.
4. Insert another keyframe.
5. Press Play in the Timeline to preview the interpolated motion.

In this first stage, transform editing is keyed manually. There is no auto-key mode, key selection/dragging in the timeline, Bezier graph editor, animation clips/actions, skeletal rigging, constraints, or persistence/serialization of animation tracks yet. The tracks currently live in memory and are cleared when the default scene is reinitialized.

## Runtime API

Use `NwrasAnimationSystem::InsertKey`, `Evaluate`, `RemoveKey`, and `Keys`. The system has no ImGui or renderer dependency and is covered by `nwras-animation-system-tests`.
