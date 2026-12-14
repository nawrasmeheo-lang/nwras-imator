#pragma once
#include <string>
#include <vector>
#include "nwras_plugin.h"
#include "scene_model.h"
struct NwrasPluginRecord {
    std::string id, name, version, author, language, entry, folder, status, description;
    std::vector<std::string> permissions, platforms;
    bool loaded = false;
};
class NwrasPluginManager {
public:
    NwrasPluginManager();
    ~NwrasPluginManager();
    void Scan();
    bool InstallFromFolder(const std::string& sourceFolder);
    bool Uninstall(std::size_t index);
    bool Load(std::size_t index);
    void Unload(std::size_t index);
    void DrawRegisteredUI();
    void DrawMenus();
    void SetRuntimeContext(NwrasScene*, NwrasEntityId*, int*, bool*, int*, int*);
    const std::vector<NwrasPluginRecord>& Plugins() const { return plugins_; }
    const std::string& LastError() const { return lastError_; }
private:
    struct LoadedLibrary { void* handle = nullptr; NwrasPluginShutdownV1 shutdown = nullptr; };
    struct PanelRecord { std::string owner, id, title; NwrasUiCallbackV1 draw = nullptr; void* userData = nullptr; bool open = true; };
    struct CommandRecord { std::string owner, id, label; void (*execute)(void*) = nullptr; void* userData = nullptr; };
    struct MenuItemRecord { std::string owner, menu, id, label, shortcut; void (*execute)(void*) = nullptr; void* userData = nullptr; };
    std::vector<NwrasPluginRecord> plugins_;
    std::vector<LoadedLibrary> libraries_;
    std::vector<PanelRecord> panels_;
    std::vector<CommandRecord> commands_;
    std::vector<MenuItemRecord> menuItems_;
    std::string lastError_, initializingPluginId_;
    NwrasHostApiV1 hostApi_{};
    NwrasUiApiV1 uiApi_{};
    NwrasScene* scene_ = nullptr;
    NwrasEntityId* selectedEntity_ = nullptr;
    int* currentFrame_ = nullptr;
    bool* playing_ = nullptr;
    int* startFrame_ = nullptr;
    int* endFrame_ = nullptr;
    static int32_t GetSelectedEntity(void*, uint32_t*);
    static int32_t GetLocalTransform(void*, uint32_t, NwrasTransformV1*);
    static int32_t SetLocalTransform(void*, uint32_t, const NwrasTransformV1*);
    static int32_t GetTimelineState(void*, NwrasTimelineStateV1*);
    static int32_t SetCurrentFrame(void*, int32_t);
    static void LogInfo(void*, const char*);
    static void LogError(void*, const char*);
    static void UiText(const char*);
    static int32_t UiButton(const char*);
    static void UiSeparator();
    static int32_t UiCheckbox(const char*, int32_t*);
    static int32_t UiInputInt(const char*, int32_t*);
    static int32_t UiSliderFloat(const char*, float*, float, float);
    static void UiSameLine();
    static int32_t RegisterPanel(void*, const NwrasPanelV1*);
    static int32_t RegisterCommand(void*, const NwrasCommandV1*);
    static int32_t RegisterMenuItem(void*, const NwrasMenuItemV1*);
};
