#include "../../native/include/nwras_plugin.h"
#include "imgui.h"
static const NwrasHostApiV1* g_host = nullptr;
static int g_clicks = 0;

static void DrawHelloPanel(void*) {
    ImGui::TextUnformatted("Hello from a native extension!");
    ImGui::Text("Button clicks: %d", g_clicks);
    if (ImGui::Button("Click me")) ++g_clicks;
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
    info->version = "0.2.0";
    info->author = "Nwras-Imator";
    NwrasPanelV1 panel{sizeof(NwrasPanelV1), "hello.panel", "Hello Extension", &DrawHelloPanel, nullptr};
    NwrasCommandV1 command{sizeof(NwrasCommandV1), "hello.command", "Run Hello Command", &RunHelloCommand, nullptr};
    if (!host_api->register_panel || host_api->register_panel(host_api->host_context, &panel) != 0) return 2;
    if (!host_api->register_command || host_api->register_command(host_api->host_context, &command) != 0) return 3;
    if (host_api->log_info) host_api->log_info(host_api->host_context, "Hello extension registered its panel and command.");
    return 0;
}
extern "C" NWRAS_PLUGIN_EXPORT void nwras_plugin_shutdown(void) {
    if (g_host && g_host->log_info) g_host->log_info(g_host->host_context, "Hello extension shutting down.");
    g_host = nullptr;
}
