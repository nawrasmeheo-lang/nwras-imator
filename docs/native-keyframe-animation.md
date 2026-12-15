# Native Keyframe Animation

NWras has a native, renderer-independent transform animation system.

## Editing

- Independent transform tracks for scene entities.
- Insert or replace a keyframe at the current integer frame.
- Select a keyframe in the Timeline, drag it to another frame, or delete it.
- Timeline displays all animated entities and the selected entity, with a shared playhead.
- Auto Key records transform edits made in the Properties panel.
- Position, rotation (Euler controls backed by quaternions), and scale are keyable.
- Per-track interpolation: Linear (position/scale lerp and quaternion SLERP), Step (hold), or Smooth (smoothstep easing for position/scale with quaternion SLERP).
- Playback supports adjustable FPS, start/end frame range, and Loop, Once, and Ping-Pong modes.

## Saving animation data

Use the Timeline's animation file path and **Save Animation** / **Load Animation** controls.
The native `.nwanim` text format stores entity IDs, interpolation mode, frame numbers, and complete transforms.
Deserialization validates the file into temporary storage before replacing the active animation data, so a malformed file does not partially overwrite existing tracks.

Animation data is saved as a separate animation file. The current project browser in the application is still a UI mock and there is not yet a complete scene-project serializer; this animation file therefore does not package meshes, materials, or the scene itself. Entity IDs must match the scene when loading.

## Runtime API

- `InsertKey`, `RemoveKey`, `MoveKey`, `SetKeyTransform`
- `SetInterpolation`, `Interpolation`, `Evaluate`
- `Serialize`, `Deserialize`, `AnimatedEntities`, `Keys`

The system has no ImGui or renderer dependency and is covered by `nwras-animation-system-tests`.

## Current scope

This is a transform animation system, not a complete character animation suite. Skeletal rigs, skinning, IK, constraints, Bezier graph editing, animation clips/NLA, audio synchronization, and full scene/project packaging are not implemented yet. Auto Key records transform edits from both the Properties panel and viewport transform gizmos.
