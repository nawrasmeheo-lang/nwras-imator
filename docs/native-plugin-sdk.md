# Native Plugin SDK

NWras-Imator extensions are native shared libraries loaded by the Extension Manager.

## Package layout

A package contains a `manifest.json` and the native library named by its `entry` field. The manifest is discovered recursively below `plugins/` and below the per-user plugin directory:

- Windows: `%USERPROFILE%/.nwras-imator/plugins/`
- Linux/macOS: `$HOME/.nwras-imator/plugins/`

The application build includes the NWras Animation example in `plugins/examples/animation/`.

## Entry point and lifecycle

A native extension exports:

- `nwras_plugin_init(const NwrasHostApiV1*, NwrasPluginInfoV1*)`
- optionally `nwras_plugin_shutdown()`

The plugin ID returned by the initializer must match the manifest ID. Register panels, commands, and menu items during initialization. Their callbacks are removed before the library is unloaded.

## Host APIs

The version-1 ABI provides logging, panel/command/menu registration, and a small ImGui-compatible UI API. The host API has optional tail callbacks for scene and timeline access. Plugins must check `struct_size` before reading optional tail fields.

The scene/timeline callbacks provide:

- selected entity ID;
- get/set local position, quaternion rotation (x,y,z,w), and scale;
- read current/start/end frame and playback state;
- set the current timeline frame.

All cross-boundary data uses fixed-width integers, floats, and plain C structs. Do not pass C++ classes, STL containers, exceptions, or ownership of memory across the ABI.

## Building

Configure the project with CMake and build the `nwras-animation` target (or the default application build). CMake copies the shared library next to its manifest under the build tree's `plugins/examples/animation/` directory. Run the application with the build directory as its working directory, open Extension Manager, rescan, and enable **NWras Animation**.

The example captures a start and end transform for the selected object, then applies linear position/scale interpolation and normalized quaternion interpolation at the current frame. It is an initial working slice, not yet a full Dope Sheet, Graph Editor, NLA, rigging, or automatic playback evaluator.

## Compatibility and security

The ABI version remains 1; new host callbacks are appended as optional fields so plugins built against the older prefix can continue to use the original API. Plugins must treat callbacks beyond the reported `struct_size` as unavailable.

Native extensions execute in-process with the application's permissions. They are **not sandboxed**. Manifest permissions are descriptive metadata only and are not an enforcement boundary. Load only trusted binaries. The folder installer validates package identity and the loader checks that the resolved binary remains inside its package directory.
