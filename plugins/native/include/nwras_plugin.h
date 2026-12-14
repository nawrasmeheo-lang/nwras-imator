#ifndef NWRAS_PLUGIN_H
#define NWRAS_PLUGIN_H

/*
 * Nwras-Imator native extension ABI - initial draft (ABI v1).
 *
 * Implement this header in C or C++. Rust extensions can use
 * `#[repr(C)]` equivalents and export the same symbol.
 *
 * ABI stability rules:
 * - Do not pass STL, C++ classes, Rust types, or exceptions across this boundary.
 * - Keep structures C-compatible and append new fields only in a future
 *   size/version-aware ABI revision.
 * - The host owns the API table and its memory.
 * - Extensions must not retain host pointers beyond the documented lifetime.
 */

#include <stdint.h>

#if defined(_WIN32)
  #define NWRAS_PLUGIN_EXPORT __declspec(dllexport)
#else
  #define NWRAS_PLUGIN_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define NWRAS_PLUGIN_ABI_VERSION 1u
#define NWRAS_PLUGIN_ENTRY_SYMBOL "nwras_plugin_init"

typedef struct NwrasHostApiV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    void* host_context;

    /* The host may replace these callbacks in later ABI revisions. */
    void (*log_info)(void* host_context, const char* message);
    void (*log_error)(void* host_context, const char* message);
} NwrasHostApiV1;

typedef struct NwrasPluginInfoV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    const char* id;       /* Stable reverse-domain id, e.g. org.example.tool */
    const char* name;
    const char* version;  /* Semantic version */
    const char* author;
} NwrasPluginInfoV1;

/*
 * Return 0 on success, non-zero on failure.
 * The host_api and info pointers are valid during this call only.
 */
typedef int32_t (*NwrasPluginInitV1)(const NwrasHostApiV1* host_api,
                                    NwrasPluginInfoV1* info);

/* Optional lifecycle function. Called before the library is unloaded. */
typedef void (*NwrasPluginShutdownV1)(void);

NWRAS_PLUGIN_EXPORT int32_t nwras_plugin_init(
    const NwrasHostApiV1* host_api,
    NwrasPluginInfoV1* info);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* NWRAS_PLUGIN_H */
