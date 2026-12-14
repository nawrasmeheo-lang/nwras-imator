#ifndef NWRAS_PLUGIN_H
#define NWRAS_PLUGIN_H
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

/* All strings are UTF-8 and borrowed for the duration of the callback. */
typedef struct NwrasUiApiV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    void (*text)(const char* text);
    int32_t (*button)(const char* label);
    void (*separator)(void);
    /* Optional tail fields: check struct_size before using them. */
    int32_t (*checkbox)(const char* label, int32_t* value);
    int32_t (*input_int)(const char* label, int32_t* value);
    int32_t (*slider_float)(const char* label, float* value, float min_value, float max_value);
    void (*same_line)(void);
} NwrasUiApiV1;
typedef void (*NwrasUiCallbackV1)(const NwrasUiApiV1* ui, void* user_data);
typedef struct NwrasPanelV1 {
    uint32_t struct_size;
    const char* id;
    const char* title;
    NwrasUiCallbackV1 draw;
    void* user_data;
} NwrasPanelV1;
typedef struct NwrasCommandV1 {
    uint32_t struct_size;
    const char* id;
    const char* label;
    void (*execute)(void* user_data);
    void* user_data;
} NwrasCommandV1;
typedef struct NwrasMenuItemV1 {
    uint32_t struct_size;
    const char* menu;
    const char* id;
    const char* label;
    const char* shortcut;
    void (*execute)(void* user_data);
    void* user_data;
} NwrasMenuItemV1;
typedef struct NwrasTransformV1 { float position[3]; float rotation_xyzw[4]; float scale[3]; } NwrasTransformV1;
typedef struct NwrasTimelineStateV1 { int32_t current_frame, start_frame, end_frame, is_playing; } NwrasTimelineStateV1;
typedef struct NwrasHostApiV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    void* host_context;
    void (*log_info)(void* host_context, const char* message);
    void (*log_error)(void* host_context, const char* message);
    int32_t (*register_panel)(void* host_context, const NwrasPanelV1* panel);
    int32_t (*register_command)(void* host_context, const NwrasCommandV1* command);
    /* Optional tail field; check host_api->struct_size before use. */
    int32_t (*register_menu_item)(void* host_context, const NwrasMenuItemV1* item);
    /* Optional scene and timeline callbacks; check struct_size first. */
    int32_t (*get_selected_entity)(void*, uint32_t*);
    int32_t (*get_local_transform)(void*, uint32_t, NwrasTransformV1*);
    int32_t (*set_local_transform)(void*, uint32_t, const NwrasTransformV1*);
    int32_t (*get_timeline_state)(void*, NwrasTimelineStateV1*);
    int32_t (*set_current_frame)(void*, int32_t);
} NwrasHostApiV1;
typedef struct NwrasPluginInfoV1 {
    uint32_t abi_version;
    uint32_t struct_size;
    const char* id;
    const char* name;
    const char* version;
    const char* author;
} NwrasPluginInfoV1;
typedef int32_t (*NwrasPluginInitV1)(const NwrasHostApiV1*, NwrasPluginInfoV1*);
typedef void (*NwrasPluginShutdownV1)(void);
NWRAS_PLUGIN_EXPORT int32_t nwras_plugin_init(const NwrasHostApiV1*, NwrasPluginInfoV1*);
#ifdef __cplusplus
}
#endif
#endif
