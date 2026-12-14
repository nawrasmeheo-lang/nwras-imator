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

Define ABI-compatible `#[repr(C)]` structs matching
`plugins/native/include/nwras_plugin.h`, use `extern "C"`, and export
`#[no_mangle]` (or `#[unsafe(no_mangle)]` on toolchains requiring it).
Function pointers and integer widths must exactly match the C header.

The UI table currently contains `text`, `button`, and `separator`, followed
by optional `checkbox`, `input_int`, `slider_float`, and `same_line`
function pointers. Check `struct_size` before reading optional tail fields.
The host owns the table and it is valid only while the callback is running.

Never unwind a Rust panic across the C ABI. Use `catch_unwind` inside exported
functions and callbacks, returning an error code from initialization. Do not
retain borrowed strings or call UI functions from worker threads.

The native C ABI loader supports shared libraries built with Rust, but this
repository does not yet include a compiled Rust sample or Cargo build target.
This guide is an authoring reference, not a prebuilt installable extension.
