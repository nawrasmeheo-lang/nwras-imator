# Nwras-Imator Extensions (SDK starter)

This directory defines the first version of the extension authoring contract for Nwras-Imator.

## Supported authoring languages

- **Python**: high-level scripts and workflow automation.
- **C++**: native extensions.
- **Rust**: native extensions compiled to a shared library.

## Important status

The project now has an initial local native extension runtime: it scans manifests, loads C++/Rust shared libraries through ABI v1, and supports host-registered panels and commands. It remains an early implementation, not a secure sandbox or a full extension marketplace. Python execution, package installation and updates, publisher signing, and permission enforcement are not implemented.

## Compatibility design

Native C++ and Rust extensions should use the same stable C ABI in `native/include/nwras_plugin.h`. Do not expose C++ classes, STL types, Rust types, or compiler-specific objects across the ABI boundary. Keep ABI structs versioned and use opaque handles.

Python extensions use the host-provided Python API described in `python/README.md`. The eventual host should pin a supported Python major/minor version and expose a narrow, documented API rather than giving scripts direct access to internal application objects.

## Package layout

A published extension should contain:

```text
my-extension/
  manifest.json
  README.md
  icon.png                 # optional
  python/                  # Python entry point, if applicable
  native/                  # source or platform binaries, if applicable
```

See `manifest.schema.json` for the initial manifest contract and `examples/` for language starter files.

## Security requirements before enabling third-party extensions

1. Treat every extension as untrusted code. Python and native libraries can execute arbitrary code with the user's permissions.
2. Never describe native DLL/shared-library loading as a security sandbox.
3. Require explicit user consent and show publisher, requested permissions, version, and source before installation or update.
4. Verify package hashes and publisher signatures; reject path traversal and unexpected files.
5. Prefer out-of-process execution for untrusted extensions. A process boundary is stronger than an in-process permission list.
6. Support disable/uninstall and keep extension data separate from project files.
7. Validate API compatibility and platform/architecture before loading.

## Suggested implementation sequence

1. Add automated ABI and loader tests across Windows, Linux, and macOS.
2. Expand the host UI API with richer controls, menus, and workspace contributions.
3. Embed a managed Python runtime and implement the documented `nwras` module.
4. Add package installation, updates, signature verification, and permission prompts.
5. Build the extension browser/store after package verification is in place.


## Native extension manager (first implementation)

The application now includes a local extension manager in `src/plugin_manager.*`.
Open **Window → Extension Manager** to rescan, enable, or disable extensions.
The manager searches:

- `./plugins/<extension-folder>/manifest.json` relative to the application working directory.
- `~/.nwras-imator/plugins/<extension-folder>/manifest.json` on Unix-like systems.
- `%USERPROFILE%/.nwras-imator/plugins/<extension-folder>/manifest.json` on Windows.

For C++ and Rust, `entry` must name a shared library relative to the extension folder.
The library must export `nwras_plugin_init`; `nwras_plugin_shutdown` is optional.
The loader checks the ABI version, structure size, and that the runtime plugin ID matches
the manifest. It also rejects entry paths that resolve outside the extension directory.

**Current limitations:** Python manifests are listed but cannot be executed yet. This manager
does not install, update, sign, sandbox, or verify downloaded packages. Native code executes
inside the application process with the user's permissions. Only load extensions from sources
you trust. The manifest reader is intentionally a small metadata reader, not a complete JSON
Schema validator.


## Extension UI registration API

ABI v1 exposes two host callbacks in `NwrasHostApiV1`:

- `register_panel`: register a titled extension panel with a draw callback.
- `register_command`: register a command button with an execute callback.

The host records registrations under the ID of the extension currently initializing. Panel callbacks receive the host-owned `NwrasUiApiV1` table, currently providing text, button, and separator controls. Panels appear as their own windows; commands appear in the **Extension Commands** window.
When an extension is disabled, its panels and commands are removed before its library
is unloaded. Callback function pointers and user data must remain valid until shutdown.
Native extension UI callbacks execute on the application's UI thread and must return
promptly. Do not invoke UI callbacks from worker threads.

The C++ example demonstrates both registrations. Build it with:

```sh
cmake -S . -B build
cmake --build build --target nwras-example-hello
```

Then open **Window → Extension Manager**, scan, and enable **C++ Hello Extension**.
CMake copies the example binary and manifest into `build/plugins/examples/cpp`, where the application can discover them when launched from the build directory. On Windows it is a DLL; on Linux
it is a shared object; on macOS it is a dylib.

The extension UI callback receives a small host-owned `NwrasUiApiV1` table (text, button,
and separator). Extensions do not include or link ImGui directly. This is an intentionally
small first UI surface; richer controls and Python UI registration are future work.
