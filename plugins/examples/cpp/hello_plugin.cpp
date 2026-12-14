#include "../../native/include/nwras_plugin.h"
static const NwrasHostApiV1* g_host = nullptr;
static int32_t g_enabled = 1;
static int32_t g_steps = 12;
static float g_strength = 0.65f;
static void DrawHelloPanel(const NwrasUiApiV1* ui, void*) {
    if (!ui || ui->abi_version != NWRAS_PLUGIN_ABI_VERSION) return;
    ui->text("Hello from a native extension!");
    if (ui->button("Click me")) ui->text("Button pressed!");
    ui->separator();
    /* Newer UI functions are optional tail fields in ABI v1. */
    if (ui->struct_size >= sizeof(NwrasUiApiV1)) {
        ui->checkbox("Enabled", &g_enabled);
        ui->input_int("Step count", &g_steps);
        ui->slider_float("Strength", &g_strength, 0.0f, 1.0f);
        ui->same_line();
        if (ui->button("Reset")) { g_steps = 12; g_strength = 0.65f; }
    }
}
static void RunHelloMenuItem(void*) {
    if (g_host && g_host->log_info)
        g_host->log_info(g_host->host_context, "Extension menu item selected.");
}
static void RunHelloCommand(void*) {
    if (g_host && g_host->log_info)
        g_host->log_info(g_host->host_context, "Hello command executed.");
}
extern "C" NWRAS_PLUGIN_EXPORT int32_t nwras_plugin_init(
    const NwrasHostApiV1* host_api, NwrasPluginInfoV1* info) {
    if (!host_api || !info || host_api->abi_version != NWRAS_PLUGIN_ABI_VERSION ||
        host_api->struct_size < sizeof(NwrasHostApiV1)) return 1;
    g_host = host_api;
    info->abi_version = NWRAS_PLUGIN_ABI_VERSION;
    info->struct_size = sizeof(NwrasPluginInfoV1);
    info->id = "org.nwras.examples.cpp-hello";
    info->name = "C++ Hello Extension";
    info->version = "0.3.0";
    info->author = "Nwras-Imator";
    NwrasPanelV1 panel{sizeof(NwrasPanelV1), "hello.panel", "Hello Extension", &DrawHelloPanel, nullptr};
    NwrasCommandV1 command{sizeof(NwrasCommandV1), "hello.command", "Run Hello Command", &RunHelloCommand, nullptr};
    if (!host_api->register_panel || host_api->register_panel(host_api->host_context, &panel) != 0) return 2;
    if (!host_api->register_command || host_api->register_command(host_api->host_context, &command) != 0) return 3;
    NwrasMenuItemV1 menuItem{sizeof(NwrasMenuItemV1), "Extensions", "hello.menu",
        "Say Hello", nullptr, &RunHelloMenuItem, nullptr};
    if (host_api->struct_size >= sizeof(NwrasHostApiV1) && host_api->register_menu_item &&
        host_api->register_menu_item(host_api->host_context, &menuItem) != 0) return 4;
    if (host_api->log_info) host_api->log_info(host_api->host_context, "Hello extension registered its panel and command.");
    return 0;
}
extern "C" NWRAS_PLUGIN_EXPORT void nwras_plugin_shutdown(void) {
    if (g_host && g_host->log_info) g_host->log_info(g_host->host_context, "Hello extension shutting down.");
    g_host = nullptr;
}
