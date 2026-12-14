# Nwras-Imator Extensions (SDK starter)

This directory defines the extension authoring contract for Nwras-Imator.

## Supported authoring languages and runtime status

- **C++:** local native shared-library loading is implemented.
- **Rust:** uses the same native C ABI and shared-library loader; build a `cdylib`.
- **Python:** manifests can be discovered, but Python execution is not integrated yet.

The extension system is an early local runtime, not a secure sandbox or a full marketplace. Python execution, package installation and updates, publisher signing, and permission enforcement are not implemented. The manager displays descriptions, declared permissions, and supported platforms, and asks for explicit confirmation before loading a native binary. This confirmation is a trust warning, not a security boundary: declared permissions are informational and native code retains the application's process privileges.

## Compatibility design

Native extensions use the stable C ABI in `native/include/nwras_plugin.h`. Do not expose C++ classes, STL types, Rust types, or compiler-specific objects across the ABI boundary. ABI v1 structures include `struct_size`; optional function pointers are appended to the end of the UI table so older extensions can continue using the original fields.

All callbacks run on the application UI thread and must return promptly. Do not call UI functions from worker threads. Strings passed to callbacks are borrowed; copy them if they must outlive the call. Never let C++ exceptions or Rust panics unwind across the C ABI.

Python extensions are described in `python/README.md`; the runtime and the `nwras` module are not yet integrated.

## Package layout

```text
my-extension/
  manifest.json
  README.md
  icon.png                 # optional
  python/                  # Python entry point, if applicable
  native/                  # source or platform binaries, if applicable
```

See `manifest.schema.json` and `examples/` for starter material.

## Native extension manager

Open **Window → Extension Manager** to rescan, enable, or disable local extensions. The manager searches:

- `./plugins/` relative to the application working directory.
- `~/.nwras-imator/plugins/` on Unix-like systems.
- `%USERPROFILE%/.nwras-imator/plugins/` on Windows.

A native manifest's `entry` names a shared library relative to its extension folder. The library exports `nwras_plugin_init`; `nwras_plugin_shutdown` is optional. The loader checks ABI version, structure size, runtime ID versus manifest ID, and rejects entry paths resolving outside the extension folder. Duplicate extension IDs are marked and cannot be loaded.

The manifest reader is a small metadata reader, not a complete JSON Schema validator. It reads `description`, `permissions`, and `platforms` for display, but does not enforce them. The Enable action opens a confirmation dialog showing publisher, version, install path, and a warning about native-code privileges. Treat manifests and native libraries as untrusted input.

## Native UI API

`NwrasHostApiV1` provides:

- `register_panel`: register a titled panel with a draw callback.
- `register_command`: register an executable command.
- `register_menu_item`: contribute an action to an extension-owned top-level menu in the main menu bar.

The host provides a host-owned `NwrasUiApiV1` table to panel callbacks:

| Function | Purpose |
|---|---|
| `text` | Display UTF-8 text |
| `button` | Draw a button; returns 1 when pressed |
| `separator` | Draw a separator |
| `checkbox` | Edit an integer-backed boolean; returns 1 when changed |
| `input_int` | Edit a 32-bit integer; returns 1 when changed |
| `slider_float` | Edit a float within a range; returns 1 when changed |
| `same_line` | Place the next control on the same row |

Menu contributions use `NwrasMenuItemV1` and specify a menu title, stable item ID, label, optional shortcut hint, callback, and user data. The host renders the menu and invokes the callback on the UI thread. Shortcut hints are display-only in this initial implementation; they are not yet registered as global keyboard bindings.

The first three UI entries are the original ABI v1 surface. The remaining entries are optional tail fields: check `ui->struct_size` before accessing them. All controls are implemented by the host; extensions must not link a second ImGui copy.

Panels appear as separate windows. Commands appear in **Extension Commands**. Registrations are associated with the extension initializing at the time. On disable, the host removes registrations before calling shutdown and unloading the library. Keep callback code and user data valid until shutdown.

## Build the C++ example

```sh
cmake -S . -B build
cmake --build build --target nwras-example-hello
```

Launch the application from the build directory, open **Window → Extension Manager**, rescan, and enable **C++ Hello Extension**. CMake copies the example binary and manifest into `build/plugins/examples/cpp`. The example demonstrates panel, command, top-level menu registration, and all available UI controls. The `Extensions → Say Hello` menu item is contributed by the extension.

## Security and known limitations

- Native libraries execute inside the application process with the user's permissions. They are **not sandboxed**.
- Do not load extensions from sources you do not trust.
- There is no package installer, updater, signature verification, permission enforcement, or online store. The manifest permission list is descriptive only; it does not restrict native code.
- Python manifests are detected but cannot execute.
- Rust can use the same ABI, but a compiled Rust sample/build target is not included.
- Automated cross-platform ABI and loader tests are still needed.

Before enabling third-party distribution, add package hash/signature verification, enforceable capability-based permissions, platform/architecture validation, automated tests, and preferably out-of-process execution for untrusted extensions.
