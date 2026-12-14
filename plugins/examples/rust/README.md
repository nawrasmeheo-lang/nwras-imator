# Rust native extension example

Rust extensions use the same C ABI as C++ and export the exact symbol
`nwras_plugin_init`. Build as a shared library (`cdylib`) for the target OS.

A minimal Cargo manifest:

```toml
[package]
name = "nwras-hello"
version = "0.1.0"
edition = "2021"

[lib]
crate-type = ["cdylib"]
```

The Rust implementation should define ABI-compatible `#[repr(C)]` structs
matching `plugins/native/include/nwras_plugin.h`, use `extern "C"`, and
export `#[no_mangle]` (or `#[unsafe(no_mangle)]` on toolchains requiring it).
Never unwind a Rust panic across the C ABI; catch it at the entry point and
return a non-zero error code.

The Rust loader and API are not wired into the application yet; this folder is
an authoring guide, not an installable extension.
