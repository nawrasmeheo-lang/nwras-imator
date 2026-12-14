#include "../../native/include/nwras_plugin.h"

static const NwrasHostApiV1* g_host = 0;

extern "C" NWRAS_PLUGIN_EXPORT int32_t nwras_plugin_init(
    const NwrasHostApiV1* host_api,
    NwrasPluginInfoV1* info) {
    if (!host_api || !info ||
        host_api->abi_version != NWRAS_PLUGIN_ABI_VERSION) {
        return 1;
    }

    g_host = host_api;
    info->abi_version = NWRAS_PLUGIN_ABI_VERSION;
    info->struct_size = sizeof(NwrasPluginInfoV1);
    info->id = "org.nwras.examples.cpp-hello";
    info->name = "C++ Hello Extension";
    info->version = "0.1.0";
    info->author = "Example Author";

    if (g_host->log_info) {
        g_host->log_info(g_host->host_context, "C++ extension initialized");
    }
    return 0;
}

extern "C" NWRAS_PLUGIN_EXPORT void nwras_plugin_shutdown(void) {
    if (g_host && g_host->log_info) {
        g_host->log_info(g_host->host_context, "C++ extension shutting down");
    }
    g_host = 0;
}
