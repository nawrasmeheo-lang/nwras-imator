#include "plugin_manager.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <regex>
#include <system_error>

#ifdef _WIN32
#  define NOMINMAX
#  include <windows.h>
#else
#  include <dlfcn.h>
#endif

namespace fs = std::filesystem;

namespace {
std::string JsonString(const std::string& json, const char* key) {
    const std::regex re(std::string("\\\"") + key + "\\\"\\s*:\\s*\\\"([^\\\"]*)\\\"");
    std::smatch match;
    return std::regex_search(json, match, re) ? match[1].str() : std::string();
}
bool IsInside(const fs::path& child, const fs::path& parent) {
    auto c = child.begin(), p = parent.begin();
    for (; p != parent.end(); ++p, ++c)
        if (c == child.end() || *c != *p) return false;
    return true;
}
void* OpenLibrary(const fs::path& path) {
#ifdef _WIN32
    return reinterpret_cast<void*>(LoadLibraryW(path.wstring().c_str()));
#else
    return dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
#endif
}
void* FindSymbol(void* handle, const char* name) {
#ifdef _WIN32
    return reinterpret_cast<void*>(GetProcAddress(reinterpret_cast<HMODULE>(handle), name));
#else
    return dlsym(handle, name);
#endif
}
void CloseLibrary(void* handle) {
    if (!handle) return;
#ifdef _WIN32
    FreeLibrary(reinterpret_cast<HMODULE>(handle));
#else
    dlclose(handle);
#endif
}
std::string PlatformError() {
#ifdef _WIN32
    return "Windows loader error " + std::to_string(GetLastError());
#else
    const char* e = dlerror(); return e ? e : "unknown dynamic loader error";
#endif
}
}

NwrasPluginManager::NwrasPluginManager() {
    hostApi_.abi_version = NWRAS_PLUGIN_ABI_VERSION;
    hostApi_.struct_size = sizeof(hostApi_);
    hostApi_.host_context = this;
    hostApi_.log_info = &LogInfo;
    hostApi_.log_error = &LogError;
}
NwrasPluginManager::~NwrasPluginManager() {
    for (std::size_t i = 0; i < libraries_.size(); ++i) Unload(i);
}
void NwrasPluginManager::LogInfo(void*, const char* message) {
    std::cout << "[Nwras plugin] " << (message ? message : "") << std::endl;
}
void NwrasPluginManager::LogError(void*, const char* message) {
    std::cerr << "[Nwras plugin error] " << (message ? message : "") << std::endl;
}
void NwrasPluginManager::Scan() {
    for (std::size_t i = 0; i < libraries_.size(); ++i) Unload(i);
    plugins_.clear(); libraries_.clear(); lastError_.clear();
    std::vector<fs::path> roots{fs::current_path() / "plugins"};
    if (const char* home = std::getenv("HOME")) roots.emplace_back(fs::path(home) / ".nwras-imator" / "plugins");
#ifdef _WIN32
    if (const char* home = std::getenv("USERPROFILE")) roots.emplace_back(fs::path(home) / ".nwras-imator" / "plugins");
#endif
    for (const auto& root : roots) {
        std::error_code ec;
        if (!fs::is_directory(root, ec)) continue;
        for (fs::directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end; it != end && !ec; it.increment(ec)) {
            if (!it->is_directory(ec)) continue;
            const fs::path folder = fs::weakly_canonical(it->path(), ec);
            if (ec) { ec.clear(); continue; }
            const fs::path manifest = folder / "manifest.json";
            std::ifstream input(manifest);
            if (!input) continue;
            const std::string json((std::istreambuf_iterator<char>(input)), {});
            NwrasPluginRecord p;
            p.folder = folder.string();
            p.id = JsonString(json, "id"); p.name = JsonString(json, "name");
            p.version = JsonString(json, "version"); p.author = JsonString(json, "author");
            p.language = JsonString(json, "language"); p.entry = JsonString(json, "entry");
            if (p.id.empty() || p.name.empty() || p.version.empty() || p.entry.empty()) p.status = "Invalid manifest";
            else if (p.language == "python") p.status = "Python runtime not integrated";
            else if (p.language != "cpp" && p.language != "rust") p.status = "Unsupported language";
            else p.status = "Ready to load";
            plugins_.push_back(std::move(p));
        }
    }
    std::sort(plugins_.begin(), plugins_.end(), [](const auto& a, const auto& b) { return a.id < b.id; });
    libraries_.resize(plugins_.size());
}
bool NwrasPluginManager::Load(std::size_t index) {
    if (index >= plugins_.size()) return false;
    auto& p = plugins_[index];
    if (p.loaded) return true;
    if (p.language != "cpp" && p.language != "rust") { lastError_ = "Only native C++/Rust plugins can be loaded in this build."; return false; }
    std::error_code ec;
    const fs::path base = fs::weakly_canonical(p.folder, ec);
    const fs::path binary = fs::weakly_canonical(base / fs::path(p.entry), ec);
    if (ec || !IsInside(binary, base) || !fs::is_regular_file(binary, ec)) {
        lastError_ = "Plugin entry is missing or escapes its plugin folder."; p.status = lastError_; return false;
    }
    void* handle = OpenLibrary(binary);
    if (!handle) { lastError_ = PlatformError(); p.status = lastError_; return false; }
    auto init = reinterpret_cast<NwrasPluginInitV1>(FindSymbol(handle, NWRAS_PLUGIN_ENTRY_SYMBOL));
    auto shutdown = reinterpret_cast<NwrasPluginShutdownV1>(FindSymbol(handle, "nwras_plugin_shutdown"));
    if (!init) { lastError_ = "Required symbol nwras_plugin_init was not found."; CloseLibrary(handle); p.status = lastError_; return false; }
    NwrasPluginInfoV1 info{}; info.abi_version = NWRAS_PLUGIN_ABI_VERSION; info.struct_size = sizeof(info);
    if (init(&hostApi_, &info) != 0 || info.abi_version != NWRAS_PLUGIN_ABI_VERSION ||
        info.struct_size < sizeof(NwrasPluginInfoV1) || !info.id || p.id != info.id) {
        lastError_ = "Plugin initialization failed or ABI/manifest identity mismatch.";
        if (shutdown) shutdown();
        CloseLibrary(handle); p.status = lastError_; return false;
    }
    libraries_[index] = {handle, shutdown};
    p.loaded = true; p.status = "Loaded"; lastError_.clear(); return true;
}
void NwrasPluginManager::Unload(std::size_t index) {
    if (index >= libraries_.size() || !libraries_[index].handle) return;
    if (libraries_[index].shutdown) libraries_[index].shutdown();
    CloseLibrary(libraries_[index].handle);
    libraries_[index] = {};
    if (index < plugins_.size()) { plugins_[index].loaded = false; plugins_[index].status = "Disabled"; }
}
