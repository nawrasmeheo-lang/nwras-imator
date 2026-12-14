#pragma once
#include <string>
#include <vector>
#include "nwras_plugin.h"

struct NwrasPluginRecord {
    std::string id, name, version, author, language, entry, folder, status;
    bool loaded = false;
};

class NwrasPluginManager {
public:
    NwrasPluginManager();
    ~NwrasPluginManager();
    void Scan();
    bool Load(std::size_t index);
    void Unload(std::size_t index);
    const std::vector<NwrasPluginRecord>& Plugins() const { return plugins_; }
    const std::string& LastError() const { return lastError_; }
private:
    struct LoadedLibrary { void* handle = nullptr; NwrasPluginShutdownV1 shutdown = nullptr; };
    std::vector<NwrasPluginRecord> plugins_;
    std::vector<LoadedLibrary> libraries_;
    std::string lastError_;
    NwrasHostApiV1 hostApi_{};
    static void LogInfo(void*, const char*);
    static void LogError(void*, const char*);
};
