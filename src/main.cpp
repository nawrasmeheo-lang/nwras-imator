#include <algorithm>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstddef>
#include <vector>
#include <cmath>
#include <string>
#include <fstream>
#include "plugin_manager.h"
#include "render_backend.h"
#include "low_end_viewport.h"
#include "scene_model.h"
#include "animation_system.h"

#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_internal.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

namespace {
constexpr ImVec4 kBackground(0.075f, 0.080f, 0.090f, 1.0f);
constexpr ImVec4 kPanel(0.115f, 0.122f, 0.137f, 1.0f);
constexpr ImVec4 kPanelDark(0.085f, 0.091f, 0.103f, 1.0f);
constexpr ImVec4 kAccent(0.92f, 0.39f, 0.17f, 1.0f);

int gTool = 0;
int gPivot = 0;
int gFrame = 1;
int gTimelineStartFrame = 1;
int gTimelineEndFrame = 250;
int gSelectedObject = 0;
int gWorkspace = 0;
int gViewportEditor = 0, gOutlinerEditor = 5, gPropertiesEditor = 6, gTimelineEditor = 1;
bool gPlaying = false;
bool gAutoKey = false;
NwrasEntityId gSelectedAnimationKeyEntity = NWrasInvalidEntity;
int gSelectedAnimationKeyFrame = -1;
bool gDraggingAnimationKey = false;
char gAnimationFilePath[256] = "animation.nwanim";
int gPlaybackFps = 24;
int gPlaybackMode = 0;
int gPlaybackDirection = 1;
bool gShowGrid = true;
bool gShowAxes = true;
bool gShowToolbar = true;
bool gShowOutliner = true;
bool gShowProperties = true;
bool gShowTimeline = true;
bool gShowStatusBar = true;
bool gShowOverlays = true;
bool gShowStatistics = false;
bool gShowViewportSidebar = false;
bool gShowGizmo = true;
bool gShowFloor = true;
bool gShowCursor = true;
int gViewMode = 0;
float gLowEndPreviewYaw = 0.62f;
float gLowEndPreviewPitch = -0.38f;
float gViewportTarget[3] = {0.0f, 0.0f, 0.0f};
float gViewportCameraDistance = 8.0f;
int gViewportShading = 0;
int gTransformMode = 0; // 0 select, 1 move, 2 rotate, 3 scale
char gOutlinerFilter[96] = "";
char gTextureImportPath[256] = "texture.ppm";
char gMaterialStatus[192] = "";
bool gShowPreferences = false;
bool gShowAbout = false;
bool gShowNewProject = false;
bool gShowOpenProject = false;
bool gShowSaveProject = false;
bool gShowShortcuts = false;
bool gShowCommandSearch = false;

bool gShowAnimationEditors = true;
bool gShowColorPicker = false;
bool gShowLayoutManager = false;
bool gShowConfirmDialog = false;
int gAnimationEditor = 0;
int gLayoutPreset = 0;
int gPendingAction = 0;
float gUiAccentColor[4] = {0.92f, 0.39f, 0.17f, 1.0f};
char gCommandSearch[128] = "";
int gThemeChoice = 0;
float gUiScale = 1.0f;
char gProjectName[128] = "Untitled Project";
char gProjectDirectory[256] = "Projects/";
char gFileFilter[96] = "";
int gSelectedRecentProject = 0;
bool gShowNotifications = false;
bool gShowEditorReference = false;
bool gShowPluginManager = false;
bool gShowRenderSettings = false;
NwrasPluginManager gPluginManager;
NwrasScene gScene;
NwrasAnimationSystem gAnimation;
NwrasEntityId gSceneRoot = NWrasInvalidEntity;
NwrasEntityId gSelectedEntity = NWrasInvalidEntity;
NwrasTextureId gCheckerTexture = NWrasInvalidTexture;
NwrasMaterialId gDefaultMaterial = NWrasInvalidMaterial;
GLuint gViewportTexture = 0;
std::vector<ImU32> gViewportPixels;
std::vector<float> gViewportDepthBuffer;

struct NwrasTransformCommand {
    NwrasEntityId entity = NWrasInvalidEntity;
    NwrasCoreTransform before{};
    NwrasCoreTransform after{};
};
std::vector<NwrasTransformCommand> gTransformHistory;
std::size_t gTransformHistoryCursor = 0;
void PushTransformCommand(NwrasEntityId entity,const NwrasCoreTransform& before,const NwrasCoreTransform& after) {
    if(entity==NWrasInvalidEntity)return;
    if(gTransformHistoryCursor<gTransformHistory.size())
        gTransformHistory.erase(gTransformHistory.begin()+static_cast<std::ptrdiff_t>(gTransformHistoryCursor),gTransformHistory.end());
    gTransformHistory.push_back({entity,before,after});
    constexpr std::size_t kMaxTransformHistory=128;
    if(gTransformHistory.size()>kMaxTransformHistory)gTransformHistory.erase(gTransformHistory.begin());
    gTransformHistoryCursor=gTransformHistory.size();
}
bool UndoTransform() {
    if(gTransformHistoryCursor==0)return false;
    const auto& command=gTransformHistory[--gTransformHistoryCursor];
    return gScene.SetEntityTransform(command.entity,command.before);
}
bool RedoTransform() {
    if(gTransformHistoryCursor>=gTransformHistory.size())return false;
    const auto& command=gTransformHistory[gTransformHistoryCursor++];
    return gScene.SetEntityTransform(command.entity,command.after);
}
int gViewportTextureWidth = 0;
int gViewportTextureHeight = 0;
void InitializeDefaultScene() {
    gTransformHistory.clear();
    gTransformHistoryCursor = 0;
    gScene.Clear();
    gAnimation.Clear();
    gSceneRoot = gScene.CreateEntity("Scene Collection");
    const auto camera = gScene.CreateEntity("Camera", gSceneRoot);
    gScene.AddCamera({camera, 50.0f, 0.1f, 1000.0f, true});
    const auto cube = gScene.CreatePrimitiveEntity("Cube", gSceneRoot);
    gCheckerTexture = gScene.CreateTexture(NwrasCreateCheckerTexture(64,64,8));
    NwrasSurfaceMaterial defaultMaterial;
    defaultMaterial.name = "Block Checker";
    defaultMaterial.baseColor = {0.92f,0.92f,0.92f,1.0f};
    defaultMaterial.baseColorTexture = gCheckerTexture;
    gDefaultMaterial = gScene.CreateMaterial(defaultMaterial);
    if (cube.success && gDefaultMaterial != NWrasInvalidMaterial) gScene.SetMaterial(cube.entity,gDefaultMaterial);
    const auto light = gScene.CreateEntity("Light", gSceneRoot);
    gScene.AddLight({light, NwrasLightComponent::Type::Directional, {1.0f,0.94f,0.82f}, 2.0f, 100.0f});
    gSelectedEntity = cube.success ? cube.entity : camera;
}
void AddScenePrimitive(const char* type) {
    const auto result = gScene.CreatePrimitiveEntity(type, gSceneRoot);
    if (result.success) {
        if (gDefaultMaterial != NWrasInvalidMaterial) gScene.SetMaterial(result.entity,gDefaultMaterial);
        gSelectedEntity = result.entity;
    }
}
void DrawSceneNode(NwrasEntityId id) {
    const auto* node = gScene.Graph().Find(id);
    if (!node) return;
    const auto children = gScene.Graph().ChildrenOf(id);
    const bool hasChildren = !children.empty();
    const bool match = gOutlinerFilter[0] == 0 || std::strstr(node->name.c_str(), gOutlinerFilter) != nullptr;
    bool childMatch = false;
    if (!match && hasChildren) for (auto child : children) {
        const auto* item = gScene.Graph().Find(child);
        if (item && std::strstr(item->name.c_str(), gOutlinerFilter)) { childMatch = true; break; }
    }
    if (!match && !childMatch) return;
    ImGui::PushID(static_cast<int>(id));
    ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanAvailWidth | (gSelectedEntity == id ? ImGuiTreeNodeFlags_Selected : 0);
    if (!hasChildren) flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;
    const bool open = ImGui::TreeNodeEx(node->name.c_str(), flags);
    if (ImGui::IsItemClicked()) gSelectedEntity = id;
    if (hasChildren && open) { for (auto child : children) DrawSceneNode(child); ImGui::TreePop(); }
    ImGui::PopID();
}

NwrasRenderBackendRegistry gRenderBackends;
const char* gTools[] = { "Select", "Move", "Rotate", "Scale" };
const char* gObjects[] = { "Camera", "Cube", "Light" };
const char* gWorkspaces[] = { "Layout", "Modeling", "Sculpting", "UV Editing", "Shading", "Animation", "Rigging", "Rendering", "Compositing" };
const char* gWorkspaceModes[] = { "OBJECT MODE", "EDIT MODE", "SCULPT MODE", "UV EDITOR", "MATERIAL PREVIEW", "POSE / ANIMATION", "RIGGING WORKSPACE", "RENDER WORKSPACE", "COMPOSITING" };

const char* gEditorTypes[] = {"3D Viewport","Timeline","Dope Sheet","Graph Editor","NLA Editor","Outliner","Properties","UV Editor","Image Editor","Text Editor","Node Editor","Console"};
const char* gEditorDescriptions[] = {"Interactive scene viewport preview.","Frame range and playback controls.","Keyframe overview editor (preview).","Animation curve editor (preview).","Nonlinear animation strips (preview).","Scene hierarchy and object list.","Object and scene settings.","UV workspace (preview; UV tools not implemented).","Image workspace (preview; image tools not implemented).","Text workspace (preview; editor not implemented).","Node workspace (preview; node graph not implemented).","Console workspace (preview; command runtime not implemented)."};
void LoadEditorAreaTypes() {
    std::ifstream in("nwras-editors.ini");
    if (in) in >> gViewportEditor >> gOutlinerEditor >> gPropertiesEditor >> gTimelineEditor;
    int* values[] = {&gViewportEditor, &gOutlinerEditor, &gPropertiesEditor, &gTimelineEditor};
    for (int* value : values) *value = std::max(0, std::min(11, *value));
}
void SaveEditorAreaTypes() {
    std::ofstream out("nwras-editors.ini", std::ios::trunc);
    if (out) out << gViewportEditor << " " << gOutlinerEditor << " " << gPropertiesEditor << " " << gTimelineEditor << "\n";
}
bool DrawEditorTypeSelector(const char* area, int* type, int defaultType) {
    ImGui::PushID(area);
    ImGui::SetNextItemWidth(132.0f);
    bool changed = ImGui::Combo("##EditorType", type, gEditorTypes, IM_ARRAYSIZE(gEditorTypes));
    if (changed) SaveEditorAreaTypes();
    ImGui::SameLine(); ImGui::TextDisabled("| %s", area);
    ImGui::PopID();
    if (*type == defaultType) return true;
    ImGui::Spacing(); ImGui::TextDisabled("EDITOR WORKSPACE"); ImGui::Separator();
    ImGui::Text("%s", gEditorTypes[*type]); ImGui::TextWrapped("%s", gEditorDescriptions[*type]);
    ImGui::Spacing(); ImGui::TextDisabled("This editor slot is switched in-place. Full editing tools for this editor type are not implemented yet.");
    ImGui::BeginChild("EditorTypePreviewCanvas", ImVec2(0, 0), true);
    ImVec2 p = ImGui::GetCursorScreenPos(); ImVec2 a = ImGui::GetContentRegionAvail(); ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilled(p, ImVec2(p.x + std::max(1.0f,a.x), p.y + std::max(1.0f,a.y)), IM_COL32(29,33,41,255));
    dl->AddText(ImVec2(p.x+18,p.y+20), IM_COL32(173,181,194,255), gEditorTypes[*type]);
    ImGui::Dummy(ImVec2(std::max(1.0f,a.x), std::max(1.0f,a.y))); ImGui::EndChild();
    return false;
}

void ApplyTheme() {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    const ImVec4 accent(gUiAccentColor[0], gUiAccentColor[1], gUiAccentColor[2], gUiAccentColor[3]);
    const bool darker = gThemeChoice == 1;
    const bool highContrast = gThemeChoice == 2;
    const ImVec4 windowBg = darker ? ImVec4(0.045f, 0.049f, 0.057f, 1.0f) :
                            highContrast ? ImVec4(0.025f, 0.028f, 0.034f, 1.0f) : kBackground;
    const ImVec4 panelBg = darker ? ImVec4(0.070f, 0.076f, 0.088f, 1.0f) :
                           highContrast ? ImVec4(0.105f, 0.112f, 0.125f, 1.0f) : kPanel;
    const ImVec4 frameBg = darker ? ImVec4(0.105f, 0.113f, 0.128f, 1.0f) :
                           highContrast ? ImVec4(0.19f, 0.20f, 0.22f, 1.0f) : ImVec4(0.16f, 0.18f, 0.21f, 1.0f);
    const ImVec4 border = highContrast ? ImVec4(0.38f, 0.41f, 0.47f, 1.0f) :
                          ImVec4(0.22f, 0.24f, 0.28f, 1.0f);

    s.WindowRounding = 0.0f;
    s.ChildRounding = 0.0f;
    s.FrameRounding = 2.0f;
    s.PopupRounding = 2.0f;
    s.ScrollbarRounding = 6.0f;
    s.GrabRounding = 3.0f;
    s.TabRounding = 0.0f;
    s.WindowBorderSize = 1.0f;
    s.ChildBorderSize = 1.0f;
    s.PopupBorderSize = 1.0f;
    s.FrameBorderSize = highContrast ? 1.0f : 0.0f;
    s.WindowPadding = ImVec2(8.0f, 6.0f);
    s.FramePadding = ImVec2(6.0f, 4.0f);
    s.ItemSpacing = ImVec2(6.0f, 4.0f);
    s.ItemInnerSpacing = ImVec2(6.0f, 5.0f);
    s.ScrollbarSize = 13.0f;
    s.GrabMinSize = 10.0f;

    ImVec4* c = s.Colors;
    c[ImGuiCol_Text] = highContrast ? ImVec4(0.97f, 0.98f, 1.0f, 1.0f) : ImVec4(0.88f, 0.90f, 0.93f, 1.0f);
    c[ImGuiCol_TextDisabled] = ImVec4(0.53f, 0.57f, 0.63f, 1.0f);
    c[ImGuiCol_WindowBg] = windowBg;
    c[ImGuiCol_ChildBg] = darker ? windowBg : ImVec4(panelBg.x * 0.78f, panelBg.y * 0.78f, panelBg.z * 0.78f, 1.0f);
    c[ImGuiCol_PopupBg] = panelBg;
    c[ImGuiCol_Border] = border;
    c[ImGuiCol_TitleBg] = windowBg;
    c[ImGuiCol_TitleBgActive] = panelBg;
    c[ImGuiCol_MenuBarBg] = windowBg;
    c[ImGuiCol_Header] = ImVec4(panelBg.x + 0.10f, panelBg.y + 0.10f, panelBg.z + 0.11f, 1.0f);
    c[ImGuiCol_HeaderHovered] = ImVec4(panelBg.x + 0.17f, panelBg.y + 0.17f, panelBg.z + 0.18f, 1.0f);
    c[ImGuiCol_HeaderActive] = ImVec4(panelBg.x + 0.22f, panelBg.y + 0.22f, panelBg.z + 0.23f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(frameBg.x + 0.025f, frameBg.y + 0.025f, frameBg.z + 0.025f, 1.0f);
    c[ImGuiCol_ButtonHovered] = ImVec4(accent.x, accent.y, accent.z, 0.48f);
    c[ImGuiCol_ButtonActive] = accent;
    c[ImGuiCol_FrameBg] = frameBg;
    c[ImGuiCol_FrameBgHovered] = ImVec4(frameBg.x + 0.07f, frameBg.y + 0.07f, frameBg.z + 0.07f, 1.0f);
    c[ImGuiCol_FrameBgActive] = ImVec4(frameBg.x + 0.11f, frameBg.y + 0.11f, frameBg.z + 0.11f, 1.0f);
    c[ImGuiCol_Tab] = windowBg;
    c[ImGuiCol_TabHovered] = ImVec4(accent.x, accent.y, accent.z, 0.55f);
    c[ImGuiCol_TabSelected] = panelBg;
    c[ImGuiCol_CheckMark] = accent;
    c[ImGuiCol_SliderGrab] = accent;
    c[ImGuiCol_SliderGrabActive] = accent;
    c[ImGuiCol_Separator] = border;
    c[ImGuiCol_ResizeGrip] = ImVec4(accent.x, accent.y, accent.z, 0.20f);
    c[ImGuiCol_ResizeGripHovered] = ImVec4(accent.x, accent.y, accent.z, 0.70f);
    c[ImGuiCol_ResizeGripActive] = accent;
    c[ImGuiCol_DockingPreview] = ImVec4(accent.x, accent.y, accent.z, 0.48f);
    c[ImGuiCol_DockingEmptyBg] = windowBg;
}

void SetupDockLayout() {
    ImGuiID dockspaceId = ImGui::GetID("NWrasMainDockspace");
    if (ImGui::DockBuilderGetNode(dockspaceId) != nullptr)
        return;

    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::DockBuilderRemoveNode(dockspaceId);
    ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockspaceId, viewport->WorkSize);

    // Blender-inspired editor arrangement: narrow tool shelf, large viewport,
    // Outliner above Properties, and an animation timeline along the bottom.
    ImGuiID center = dockspaceId;
    ImGuiID left = 0, right = 0, bottom = 0;
    ImGuiID outliner = 0, properties = 0;
    ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.070f, &left, &center);
    ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.225f, &right, &center);
    ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.205f, &bottom, &center);
    ImGui::DockBuilderSplitNode(right, ImGuiDir_Down, 0.64f, &properties, &outliner);

    ImGui::DockBuilderDockWindow("Toolbar", left);
    ImGui::DockBuilderDockWindow("3D Viewport", center);
    ImGui::DockBuilderDockWindow("Outliner", outliner);
    ImGui::DockBuilderDockWindow("Properties", properties);
    ImGui::DockBuilderDockWindow("Timeline", bottom);
    ImGui::DockBuilderFinish(dockspaceId);
}

void DrawTopBar() {
    if (!ImGui::BeginMainMenuBar()) return;
    ImGui::TextColored(kAccent, "NW");
    ImGui::SameLine();
    ImGui::TextUnformatted("nwras imator");
    ImGui::SameLine();
    ImGui::TextDisabled("|");
    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("New Project", "Ctrl+N")) gShowNewProject = true;
        if (ImGui::MenuItem("Open Project", "Ctrl+O")) gShowOpenProject = true;
        if (ImGui::MenuItem("Save Project", "Ctrl+S")) gShowSaveProject = true;
        ImGui::Separator();
        if (ImGui::BeginMenu("Open Recent")) {
            ImGui::MenuItem("Untitled Project");
            ImGui::MenuItem("Minecraft Animation");
            ImGui::MenuItem("Character Test");
            ImGui::Separator();
            ImGui::MenuItem("Clear Recent Files", nullptr, false, false);
            ImGui::EndMenu();
        }
        ImGui::Separator();
        ImGui::MenuItem("Recover Last Session", nullptr, false, false);
        ImGui::MenuItem("Exit", "Alt+F4");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Edit")) {
        if (ImGui::MenuItem("Undo", "Ctrl+Z", false, gTransformHistoryCursor>0)) UndoTransform();
        if (ImGui::MenuItem("Redo", "Ctrl+Shift+Z", false, gTransformHistoryCursor<gTransformHistory.size())) RedoTransform();
        ImGui::Separator();
        ImGui::MenuItem("Cut", "Ctrl+X", false, false);
        ImGui::MenuItem("Copy", "Ctrl+C", false, false);
        ImGui::MenuItem("Paste", "Ctrl+V", false, false);
        ImGui::MenuItem("Duplicate", "Shift+D", false, false);
        ImGui::Separator();
        ImGui::MenuItem("Rename", "F2", false, false);
        ImGui::MenuItem("Delete", "X", false, false);
        ImGui::Separator();
        if (ImGui::BeginMenu("Preferences")) {
            if (ImGui::MenuItem("General")) gShowPreferences = true;
            if (ImGui::MenuItem("Interface")) gShowPreferences = true;
            if (ImGui::MenuItem("System")) gShowPreferences = true;
            ImGui::EndMenu();
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("View")) {
        ImGui::MenuItem("Toolbar", nullptr, &gShowToolbar);
        ImGui::MenuItem("Grid", nullptr, &gShowGrid);
        ImGui::MenuItem("Axes", nullptr, &gShowAxes);
        ImGui::MenuItem("Overlays", nullptr, &gShowOverlays);
        ImGui::MenuItem("Statistics", nullptr, &gShowStatistics);
        ImGui::Separator();
        ImGui::MenuItem("Frame Selected", "Numpad .");
        ImGui::MenuItem("Toggle Perspective", "Numpad 5");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Workspace")) {
        for (int i = 0; i < 9; ++i)
            if (ImGui::MenuItem(gWorkspaces[i], nullptr, gWorkspace == i)) gWorkspace = i;
        ImGui::EndMenu();
    }
    ImGui::SameLine();
    ImGui::SetNextItemWidth(132.0f);
    ImGui::Combo("##WorkspaceQuick", &gWorkspace, gWorkspaces, 9);
    if (ImGui::BeginMenu("Add")) {
        if (ImGui::BeginMenu("Mesh")) {
            ImGui::MenuItem("Cube"); ImGui::MenuItem("UV Sphere");
            ImGui::MenuItem("Cylinder"); ImGui::MenuItem("Plane");
            ImGui::MenuItem("Cone"); ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Curve")) {
            ImGui::MenuItem("Bezier"); ImGui::MenuItem("Circle"); ImGui::EndMenu();
        }
        ImGui::MenuItem("Camera"); ImGui::MenuItem("Light");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Select")) {
        ImGui::MenuItem("All", "A"); ImGui::MenuItem("None", "Alt+A");
        ImGui::MenuItem("Invert", "Ctrl+I"); ImGui::Separator();
        ImGui::MenuItem("Select Linked", "L");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Object")) {
        ImGui::MenuItem("Transform"); ImGui::MenuItem("Set Origin");
        ImGui::MenuItem("Parent"); ImGui::MenuItem("Duplicate", "Shift+D");
        ImGui::MenuItem("Delete", "X");
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Render")) {
        if (ImGui::MenuItem("Render Settings")) gShowRenderSettings = true;
        ImGui::Separator();
        ImGui::MenuItem("Render Image", "F12", false, false);
        ImGui::MenuItem("Render Animation", "Ctrl+F12", false, false);
        ImGui::MenuItem("View Render", nullptr, false, false);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Window")) {
        if (ImGui::BeginMenu("Editor Areas")) {
            ImGui::TextDisabled("SHOW / HIDE DOCKABLE EDITORS");
            ImGui::Separator();
            ImGui::MenuItem("Toolbar", nullptr, &gShowToolbar);
            ImGui::MenuItem("Outliner", nullptr, &gShowOutliner);
            ImGui::MenuItem("Properties", nullptr, &gShowProperties);
            ImGui::MenuItem("Timeline", nullptr, &gShowTimeline);
            ImGui::MenuItem("Animation Editors", nullptr, &gShowAnimationEditors);
            ImGui::MenuItem("Status Bar", nullptr, &gShowStatusBar);
            ImGui::EndMenu();
        }
        if (ImGui::MenuItem("Save Workspace Layout"))
            ImGui::SaveIniSettingsToDisk("nwras-workspace.ini");
        ImGui::Separator();
        if (ImGui::MenuItem("Animation Editors")) gShowAnimationEditors = !gShowAnimationEditors;
        if (ImGui::MenuItem("Color Picker")) gShowColorPicker = true;
        if (ImGui::MenuItem("Workspace Layouts")) gShowLayoutManager = true;
        if (ImGui::MenuItem("Notifications")) gShowNotifications = true;
        if (ImGui::MenuItem("Editor Type Reference")) gShowEditorReference = true;
        if (ImGui::MenuItem("Extension Manager")) gShowPluginManager = true;
        ImGui::Separator();
        ImGui::MenuItem("Reset Workspace", nullptr, false, false);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Help")) {
        if (ImGui::MenuItem("Search Commands", "F3")) gShowCommandSearch = true;
        if (ImGui::MenuItem("Keyboard Shortcuts")) gShowShortcuts = true;
        ImGui::Separator();
        ImGui::MenuItem("Quick Start Guide", nullptr, false, false);
        ImGui::MenuItem("Documentation", nullptr, false, false);
        ImGui::MenuItem("Report a Bug", nullptr, false, false);
        ImGui::Separator();
        if (ImGui::MenuItem("About nwras imator")) gShowAbout = true;
        ImGui::EndMenu();
    }
    gPluginManager.DrawMenus();
    ImGui::EndMainMenuBar();
}
void DrawToolbar() {
    if (!gShowToolbar) return;
    ImGui::Begin("Toolbar");
    ImGui::TextDisabled("ACTIVE WORKSPACE");
    ImGui::Text("%s", gWorkspaces[gWorkspace]);
    ImGui::Separator();
    const char* toolSets[9][4] = {
        {"Select", "Move", "Rotate", "Scale"},
        {"Select", "Extrude", "Inset", "Bevel"},
        {"Draw", "Smooth", "Grab", "Flatten"},
        {"Select UV", "Move UV", "Rotate UV", "Scale UV"},
        {"Select", "Sample", "Paint", "Preview"},
        {"Select", "Keyframe", "Marker", "Playback"},
        {"Select", "Bones", "Parent", "Pose"},
        {"Render", "Preview", "Camera", "Output"},
        {"Select", "Connect", "Reroute", "Frame"}
    };
    const char* toolHints[] = {"Select elements in the active editor.", "Move the selected element or control.", "Rotate the selected element.", "Scale the selected element."};
    ImGui::TextDisabled("TOOLS");
    for (int i = 0; i < 4; ++i) {
        ImGui::PushID(i);
        bool selected = gTool == i;
        ImVec4 buttonColor = selected ? ImVec4(gUiAccentColor[0], gUiAccentColor[1], gUiAccentColor[2], 0.30f) : ImGui::GetStyleColorVec4(ImGuiCol_FrameBg);
        ImGui::PushStyleColor(ImGuiCol_Header, buttonColor);
        ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4(gUiAccentColor[0], gUiAccentColor[1], gUiAccentColor[2], 0.22f));
        if (ImGui::Selectable(toolSets[gWorkspace][i], selected, 0, ImVec2(0, 32))) gTool = i;
        ImGui::PopStyleColor(2);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", toolHints[i]);
        ImGui::PopID();
    }
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled("VIEW ORIENTATION");
    if (ImGui::Button("Front", ImVec2(-1, 25))) gViewMode = 1;
    if (ImGui::Button("Side", ImVec2(-1, 25))) gViewMode = 2;
    if (ImGui::Button("Top", ImVec2(-1, 25))) gViewMode = 3;
    ImGui::Separator();
    ImGui::TextDisabled("TRANSFORM PIVOT");
    const char* pivots[] = {"Median Point", "3D Cursor", "Individual Origins"};
    ImGui::SetNextItemWidth(-1);
    ImGui::Combo("##Pivot", &gPivot, pivots, 3);
    ImGui::End();
}
void DrawViewport() {
    gTransformMode = gTool;
    ImGui::Begin("3D Viewport");
    if (!DrawEditorTypeSelector("3D Viewport", &gViewportEditor, 0)) { ImGui::End(); return; }
    ImGui::BeginChild("ViewportHeader", ImVec2(0, 34), false);
    ImGui::TextDisabled("%s", gWorkspaceModes[gWorkspace]);
    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();
    const char* viewModes[] = {"User Perspective", "Front Orthographic", "Side Orthographic", "Top Orthographic"};
    ImGui::SetNextItemWidth(142.0f);
    ImGui::Combo("##ViewMode", &gViewMode, viewModes, 4);
    ImGui::SameLine();
    if (ImGui::SmallButton("Frame")) {}
    ImGui::SameLine();
    if (ImGui::SmallButton(gShowGizmo ? "Gizmo" : "Gizmo Off")) gShowGizmo = !gShowGizmo;
    ImGui::SameLine();
    if (ImGui::SmallButton(gShowViewportSidebar ? "Sidebar On" : "Sidebar")) gShowViewportSidebar = !gShowViewportSidebar;
    ImGui::SameLine();
    if (ImGui::SmallButton("Overlays")) ImGui::OpenPopup("ViewportOverlays");
    if (ImGui::BeginPopup("ViewportOverlays")) {
        ImGui::MenuItem("Grid", nullptr, &gShowGrid);
        ImGui::MenuItem("Axes", nullptr, &gShowAxes);
        ImGui::MenuItem("Floor", nullptr, &gShowFloor);
        ImGui::MenuItem("3D Cursor", nullptr, &gShowCursor);
        ImGui::MenuItem("Statistics", nullptr, &gShowStatistics);
        ImGui::MenuItem("All Overlays", nullptr, &gShowOverlays);
        ImGui::EndPopup();
    }
    ImGui::SameLine();
    const char* shadingModes[] = {"Solid", "Material", "Rendered", "Wireframe"};
    ImGui::SetNextItemWidth(92.0f);
    ImGui::Combo("##Shading", &gViewportShading, shadingModes, 4);
    ImGui::EndChild();

    ImVec2 origin = ImGui::GetCursorScreenPos();
    ImVec2 avail = ImGui::GetContentRegionAvail();
    avail.x = std::max(1.0f, avail.x);
    avail.y = std::max(1.0f, avail.y);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(origin, ImVec2(origin.x + avail.x, origin.y + avail.y), IM_COL32(32, 35, 42, 255));
    if (gShowGrid && gShowFloor) {
        const float cx = origin.x + avail.x * 0.50f;
        const float cy = origin.y + avail.y * 0.61f;
        const float span = std::max(80.0f, std::min(avail.x, avail.y) * 0.62f);
        for (int i = -12; i <= 12; ++i) {
            float t = static_cast<float>(i) / 12.0f;
            ImU32 col = i == 0 ? IM_COL32(93, 105, 119, 175) : IM_COL32(61, 67, 78, 125);
            draw->AddLine(ImVec2(cx-span, cy+t*span*0.28f), ImVec2(cx+span, cy+t*span*0.28f), col);
            draw->AddLine(ImVec2(cx+t*span, cy-span*0.34f), ImVec2(cx+t*span, cy+span*0.34f), col);
        }
        if (gShowAxes) {
            draw->AddLine(ImVec2(cx,cy), ImVec2(cx+65,cy), IM_COL32(205,83,76,255), 2.0f);
            draw->AddLine(ImVec2(cx,cy), ImVec2(cx,cy-65), IM_COL32(91,177,116,255), 2.0f);
            draw->AddCircleFilled(ImVec2(cx,cy), 3.0f, IM_COL32(225,225,230,255));
        }
        if (gShowCursor) draw->AddCircle(ImVec2(cx+34.0f,cy-25.0f), 7.0f, IM_COL32(220,220,225,230), 16, 1.5f);
    }
    // Legacy-GPU fallback: a small CPU-projected solid preview primitive.
    // Drag with the middle mouse button over the viewport to orbit the sample.
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const bool mouseInCanvas = mouse.x >= origin.x && mouse.x <= origin.x + avail.x &&
                               mouse.y >= origin.y && mouse.y <= origin.y + avail.y;
    ImGuiIO& viewportIO = ImGui::GetIO();
    if (mouseInCanvas && ImGui::IsMouseDragging(ImGuiMouseButton_Middle)) {
        const float dx = viewportIO.MouseDelta.x;
        const float dy = viewportIO.MouseDelta.y;
        if (viewportIO.KeyShift) {
            const float panScale = gViewportCameraDistance * 0.0022f;
            const float cy = std::cos(gLowEndPreviewYaw), sy = std::sin(gLowEndPreviewYaw);
            const float cp = std::cos(gLowEndPreviewPitch), sp = std::sin(gLowEndPreviewPitch);
            const float moveRight = -dx * panScale;
            const float moveUp = dy * panScale;
            gViewportTarget[0] += moveRight * cy + moveUp * sy * sp;
            gViewportTarget[1] += moveUp * cp;
            gViewportTarget[2] -= moveRight * sy + moveUp * cy * sp;
        } else {
            gLowEndPreviewYaw += dx * 0.009f;
            gLowEndPreviewPitch = std::max(-1.45f, std::min(1.45f,
                gLowEndPreviewPitch + dy * 0.009f));
        }
    }
    if (mouseInCanvas && viewportIO.MouseWheel != 0.0f) {
        gViewportCameraDistance *= std::pow(0.88f, viewportIO.MouseWheel);
        gViewportCameraDistance = std::max(1.0f, std::min(250.0f, gViewportCameraDistance));
    }
    if (mouseInCanvas && ImGui::IsKeyPressed(ImGuiKey_Home)) {
        gViewportTarget[0] = gViewportTarget[1] = gViewportTarget[2] = 0.0f;
        gViewportCameraDistance = 8.0f;
        gLowEndPreviewYaw = 0.62f;
        gLowEndPreviewPitch = -0.38f;
    }
    // Low-resolution software rasterizer with a real per-pixel depth buffer.
    const float aspect = avail.x / std::max(1.0f, avail.y);
    const int rasterWidth = aspect >= 1.0f ? 480 : std::max(180, static_cast<int>(360.0f * aspect));
    const int rasterHeight = aspect >= 1.0f ? std::max(180, static_cast<int>(480.0f / aspect)) : 360;
    if (mouseInCanvas && ImGui::IsKeyPressed(ImGuiKey_G)) gTransformMode = 1;
    if (mouseInCanvas && ImGui::IsKeyPressed(ImGuiKey_R)) gTransformMode = 2;
    if (mouseInCanvas && ImGui::IsKeyPressed(ImGuiKey_S)) gTransformMode = 3;
    if (mouseInCanvas && ImGui::IsKeyPressed(ImGuiKey_Escape)) gTransformMode = 0;
    gTool = gTransformMode;
    static int activeAxis = -1;
    static ImVec2 dragStart{};
    static NwrasCoreTransform dragTransform{};
    static NwrasEntityId dragEntity = NWrasInvalidEntity;
    const auto* selectedNode = gScene.Graph().Find(gSelectedEntity);
    ImVec2 objectScreen(origin.x+avail.x*0.5f, origin.y+avail.y*0.5f);
    const bool haveObjectScreen = selectedNode != nullptr;
    if (selectedNode) {
        const auto world = gScene.Graph().WorldMatrix(gSelectedEntity);
        const float wx=world.value[12]-gViewportTarget[0], wy=world.value[13]-gViewportTarget[1], wz=world.value[14]-gViewportTarget[2];
        const float cy=std::cos(gLowEndPreviewYaw), sy=std::sin(gLowEndPreviewYaw);
        const float cp=std::cos(gLowEndPreviewPitch), sp=std::sin(gLowEndPreviewPitch);
        const float rx=wx*cy+wz*sy, rz=-wx*sy+wz*cy;
        const float ry=wy*cp-rz*sp, cameraZ=wy*sp+rz*cp;
        const float depth=std::max(0.15f,gViewportCameraDistance-cameraZ);
        const float focal=3.4f*static_cast<float>(std::min(rasterWidth,rasterHeight))*0.62f;
        objectScreen=ImVec2(origin.x+avail.x*0.5f+rx*focal/depth,origin.y+avail.y*0.5f-ry*focal/depth);
    }
    auto projectGizmoAxis = [&](int axis) {
        const float ax=axis==0?1.0f:0.0f, ay=axis==1?1.0f:0.0f, az=axis==2?1.0f:0.0f;
        const float cy=std::cos(gLowEndPreviewYaw), sy=std::sin(gLowEndPreviewYaw);
        const float cp=std::cos(gLowEndPreviewPitch), sp=std::sin(gLowEndPreviewPitch);
        const float rx=ax*cy+az*sy, rz=-ax*sy+az*cy;
        const float ry=ay*cp-rz*sp, rz2=ay*sp+rz*cp;
        const float depth=std::max(0.2f,gViewportCameraDistance-rz2*1.15f);
        const float focal=3.4f*static_cast<float>(std::min(rasterWidth,rasterHeight))*0.62f;
        return ImVec2(objectScreen.x+rx*1.15f*focal/depth,objectScreen.y-ry*1.15f*focal/depth);
    };
    auto segmentDistance = [](ImVec2 p,ImVec2 a,ImVec2 b) {
        const float dx=b.x-a.x,dy=b.y-a.y,length2=dx*dx+dy*dy;
        const float t=length2>0.001f?std::max(0.0f,std::min(1.0f,((p.x-a.x)*dx+(p.y-a.y)*dy)/length2)):0.0f;
        const float ex=p.x-(a.x+t*dx),ey=p.y-(a.y+t*dy);
        return std::sqrt(ex*ex+ey*ey);
    };
    if(activeAxis<0 && haveObjectScreen && mouseInCanvas && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && gTransformMode>0) {
        float best=13.0f;
        for(int axis=0;axis<3;++axis){const float d=segmentDistance(mouse,objectScreen,projectGizmoAxis(axis));if(d<best){best=d;activeAxis=axis;}}
        if(activeAxis>=0){dragStart=mouse;dragEntity=gSelectedEntity;dragTransform=selectedNode->local;}
    }
    if(activeAxis>=0 && ImGui::IsMouseDown(ImGuiMouseButton_Left) && dragEntity==gSelectedEntity) {
        const ImVec2 axisEnd=projectGizmoAxis(activeAxis);
        const float axisX=axisEnd.x-objectScreen.x,axisY=axisEnd.y-objectScreen.y;
        const float axisLength2=axisX*axisX+axisY*axisY;
        const float axisLength=std::sqrt(std::max(1.0f,axisLength2));
        const float mouseX=mouse.x-dragStart.x,mouseY=mouse.y-dragStart.y;
        const float axisPixels=(mouseX*axisX+mouseY*axisY)/axisLength;
        const float worldAmount=axisPixels*1.15f/axisLength;
        NwrasCoreTransform updated=dragTransform;
        const auto* node=gScene.Graph().Find(dragEntity);
        const NwrasMat4 parent=node&&node->parent!=NWrasInvalidEntity?
            gScene.Graph().WorldMatrix(node->parent):NwrasMat4::Identity();
        auto worldVectorToParent=[&](float x,float y,float z,NwrasCoreVec3& out) {
            const float a=parent.value[0],b=parent.value[4],c=parent.value[8];
            const float d=parent.value[1],e=parent.value[5],f=parent.value[9];
            const float g=parent.value[2],h=parent.value[6],i=parent.value[10];
            const float det=a*(e*i-f*h)-b*(d*i-f*g)+c*(d*h-e*g);
            if(std::fabs(det)<1.0e-8f)return false;
            const float inv=1.0f/det;
            out.x=((e*i-f*h)*x+(c*h-b*i)*y+(b*f-c*e)*z)*inv;
            out.y=((f*g-d*i)*x+(a*i-c*g)*y+(c*d-a*f)*z)*inv;
            out.z=((d*h-e*g)*x+(b*g-a*h)*y+(a*e-b*d)*z)*inv;
            return true;
        };
        const float axisXWorld=activeAxis==0?1.0f:0.0f;
        const float axisYWorld=activeAxis==1?1.0f:0.0f;
        const float axisZWorld=activeAxis==2?1.0f:0.0f;
        if(gTransformMode==1) {
            NwrasCoreVec3 localDelta{};
            if(worldVectorToParent(axisXWorld*worldAmount,axisYWorld*worldAmount,axisZWorld*worldAmount,localDelta)) {
                updated.position.x+=localDelta.x;updated.position.y+=localDelta.y;updated.position.z+=localDelta.z;
            }
        } else if(gTransformMode==3) {
            const float factor=std::max(0.001f,1.0f+axisPixels*0.01f);
            if(activeAxis==0)updated.scale.x=std::max(0.001f,dragTransform.scale.x*factor);
            else if(activeAxis==1)updated.scale.y=std::max(0.001f,dragTransform.scale.y*factor);
            else updated.scale.z=std::max(0.001f,dragTransform.scale.z*factor);
        } else if(gTransformMode==2) {
            NwrasCoreVec3 localAxis{};
            if(worldVectorToParent(axisXWorld,axisYWorld,axisZWorld,localAxis)) {
                const float length=std::sqrt(localAxis.x*localAxis.x+localAxis.y*localAxis.y+localAxis.z*localAxis.z);
                if(length>1.0e-7f) {
                    localAxis.x/=length;localAxis.y/=length;localAxis.z/=length;
                    const float angle=axisPixels*0.01f,half=angle*0.5f,sn=std::sin(half),cs=std::cos(half);
                    const NwrasQuaternion q{localAxis.x*sn,localAxis.y*sn,localAxis.z*sn,cs};
                    const auto& a=dragTransform.rotation;
                    updated.rotation={q.w*a.x+q.x*a.w+q.y*a.z-q.z*a.y,q.w*a.y-q.x*a.z+q.y*a.w+q.z*a.x,
                                      q.w*a.z+q.x*a.y-q.y*a.x+q.z*a.w,q.w*a.w-q.x*a.x-q.y*a.y-q.z*a.z};
                }
            }
        }
        gScene.SetEntityTransform(dragEntity,updated);
        if(gAutoKey) gAnimation.InsertKey(dragEntity,gFrame,updated);
    }
    if(activeAxis>=0 && ImGui::IsMouseReleased(ImGuiMouseButton_Left)){
        if(dragEntity==gSelectedEntity) {
            const auto* finalNode=gScene.Graph().Find(dragEntity);
            if(finalNode) PushTransformCommand(dragEntity,dragTransform,finalNode->local);
        }
        activeAxis=-1;dragEntity=NWrasInvalidEntity;
    }
    if(mouseInCanvas && viewportIO.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z)) {
        if(viewportIO.KeyShift)RedoTransform();else UndoTransform();
    }
    if (activeAxis<0 && gTransformMode==0 && mouseInCanvas && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        NwrasEntityId picked = NWrasInvalidEntity;
        const float pixelX = (mouse.x - origin.x) * static_cast<float>(rasterWidth) / avail.x;
        const float pixelY = (mouse.y - origin.y) * static_cast<float>(rasterHeight) / avail.y;
        if (PickNwrasSceneMesh(gScene, gLowEndPreviewYaw, gLowEndPreviewPitch,
                gViewportTarget[0], gViewportTarget[1], gViewportTarget[2], gViewportCameraDistance,
                rasterWidth, rasterHeight, pixelX, pixelY, picked)) {
            gSelectedEntity = picked;
        }
    }
    if (RenderNwrasSceneMeshPreview(gScene, gLowEndPreviewYaw, gLowEndPreviewPitch,
            gViewportTarget[0], gViewportTarget[1], gViewportTarget[2], gViewportCameraDistance,
            gSelectedEntity, rasterWidth, rasterHeight, gViewportPixels, gViewportDepthBuffer)) {
        if (gViewportTexture == 0) glGenTextures(1, &gViewportTexture);
        glBindTexture(GL_TEXTURE_2D, gViewportTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
        if (gViewportTextureWidth != rasterWidth || gViewportTextureHeight != rasterHeight) {
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, rasterWidth, rasterHeight, 0,
                         GL_RGBA, GL_UNSIGNED_BYTE, gViewportPixels.data());
            gViewportTextureWidth = rasterWidth;
            gViewportTextureHeight = rasterHeight;
        } else {
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, rasterWidth, rasterHeight,
                            GL_RGBA, GL_UNSIGNED_BYTE, gViewportPixels.data());
        }
        draw->AddImage((ImTextureID)(intptr_t)gViewportTexture,
            origin, ImVec2(origin.x + avail.x, origin.y + avail.y),
            ImVec2(0,1), ImVec2(1,0));
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    if (gShowGizmo && haveObjectScreen && gTransformMode>0) {
        const ImU32 axisColors[3]={IM_COL32(225,83,76,255),IM_COL32(92,190,120,255),IM_COL32(95,145,225,255)};
        for(int axis=0;axis<3;++axis) {
            const ImVec2 end=projectGizmoAxis(axis);
            const ImU32 color=activeAxis==axis?IM_COL32(255,220,105,255):axisColors[axis];
            draw->AddLine(objectScreen,end,color,activeAxis==axis?4.0f:3.0f);
            draw->AddCircleFilled(end,4.0f,color);
            const char* label=axis==0?"X":axis==1?"Y":"Z";
            draw->AddText(ImVec2(end.x+4,end.y-9),color,label);
        }
        draw->AddCircleFilled(objectScreen,4.0f,IM_COL32(240,240,245,255));
    }
    if (gShowOverlays) {
        draw->AddText(ImVec2(origin.x+12,origin.y+10), IM_COL32(160,166,177,255), "CPU VIEWPORT  |  MMB Orbit  |  Shift+MMB Pan  |  Wheel Zoom  |  Home Reset");
        draw->AddText(ImVec2(origin.x+12,origin.y+29), IM_COL32(202,207,216,255), gObjects[gSelectedObject]);
        if (gShowStatistics)
            draw->AddText(ImVec2(origin.x+12,origin.y+48), IM_COL32(190,194,202,255), "Scene rasterizer  |  CPU depth buffer");
    }
    ImGui::Dummy(avail);
    if (gShowViewportSidebar) {
        float sideHeight = std::max(100.0f, std::min(300.0f, avail.y-16.0f));
        ImGui::SetCursorScreenPos(ImVec2(origin.x+avail.x-205.0f, origin.y+8.0f));
        ImGui::BeginChild("ViewportSidebar", ImVec2(195.0f, sideHeight), true);
        ImGui::TextDisabled("VIEW SIDEBAR");
        ImGui::Separator();
        if (ImGui::BeginTabBar("ViewportSidebarTabs")) {
            if (ImGui::BeginTabItem("Item")) {
                ImGui::TextDisabled("TRANSFORM");
                float sidebarValue[3] = {0.0f,0.0f,0.0f};
                ImGui::DragFloat3("Location", sidebarValue, 0.1f);
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Tool")) {
                ImGui::TextUnformatted(gTools[gTool]);
                ImGui::TextDisabled("Tool options preview");
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("View")) {
                ImGui::Checkbox("Grid", &gShowGrid);
                ImGui::Checkbox("Gizmo", &gShowGizmo);
                ImGui::Checkbox("Overlays", &gShowOverlays);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
        ImGui::EndChild();
    }
    if (ImGui::BeginPopupContextWindow("ViewportContextMenu", ImGuiPopupFlags_MouseButtonRight)) {
        if (ImGui::BeginMenu("Transform")) {
            ImGui::MenuItem("Move", "G"); ImGui::MenuItem("Rotate", "R"); ImGui::MenuItem("Scale", "S");
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            if (ImGui::MenuItem("Perspective", nullptr, gViewMode==0)) gViewMode=0;
            if (ImGui::MenuItem("Front", nullptr, gViewMode==1)) gViewMode=1;
            if (ImGui::MenuItem("Side", nullptr, gViewMode==2)) gViewMode=2;
            if (ImGui::MenuItem("Top", nullptr, gViewMode==3)) gViewMode=3;
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Shading")) {
            if (ImGui::MenuItem("Solid", nullptr, gViewportShading==0)) gViewportShading=0;
            if (ImGui::MenuItem("Material Preview", nullptr, gViewportShading==1)) gViewportShading=1;
            if (ImGui::MenuItem("Rendered", nullptr, gViewportShading==2)) gViewportShading=2;
            if (ImGui::MenuItem("Wireframe", nullptr, gViewportShading==3)) gViewportShading=3;
            ImGui::EndMenu();
        }
        ImGui::Separator();
        ImGui::MenuItem("Show Grid", nullptr, &gShowGrid);
        ImGui::MenuItem("Show Axes", nullptr, &gShowAxes);
        ImGui::MenuItem("Show Sidebar", nullptr, &gShowViewportSidebar);
        ImGui::MenuItem("Show Overlays", nullptr, &gShowOverlays);
        ImGui::EndPopup();
    }
    ImGui::End();
}
void DrawOutliner() {
    if (!gShowOutliner) return;
    ImGui::Begin("Outliner");
    if (!DrawEditorTypeSelector("Outliner", &gOutlinerEditor, 5)) { ImGui::End(); return; }
    ImGui::TextDisabled("SCENE HIERARCHY");
    ImGui::SameLine();
    if (ImGui::SmallButton("+ Add")) ImGui::OpenPopup("AddSceneEntity");
    if (ImGui::BeginPopup("AddSceneEntity")) {
        if (ImGui::BeginMenu("Mesh")) {
            if (ImGui::MenuItem("Cube")) AddScenePrimitive("Cube");
            if (ImGui::MenuItem("Plane")) AddScenePrimitive("Plane");
            if (ImGui::MenuItem("UV Sphere")) AddScenePrimitive("UV Sphere");
            ImGui::EndMenu();
        }
        if (ImGui::MenuItem("Camera")) {
            auto id=gScene.CreateEntity("Camera",gSceneRoot);
            if (gScene.AddCamera({id,50.0f,0.1f,1000.0f,false})) gSelectedEntity=id;
        }
        if (ImGui::MenuItem("Point Light")) {
            auto id=gScene.CreateEntity("Point Light",gSceneRoot);
            if (gScene.AddLight({id,NwrasLightComponent::Type::Point,{1,1,1},1.0f,10.0f})) gSelectedEntity=id;
        }
        ImGui::EndPopup();
    }
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##OutlinerFilter","Search objects...",gOutlinerFilter,sizeof(gOutlinerFilter));
    ImGui::Spacing(); ImGui::TextDisabled("COLLECTIONS"); ImGui::Separator();
    if (gSceneRoot != NWrasInvalidEntity) DrawSceneNode(gSceneRoot);
    ImGui::Separator();
    ImGui::TextDisabled("%d ENTITIES  |  %d MESH ASSETS",static_cast<int>(gScene.EntityCount()),static_cast<int>(gScene.MeshAssetCount()));
    ImGui::End();
}
void DrawProperties() {
    if (!gShowProperties) return;
    ImGui::Begin("Properties");
    if (!DrawEditorTypeSelector("Properties", &gPropertiesEditor, 6)) { ImGui::End(); return; }
    NwrasSceneNode* node=gScene.Graph().Find(gSelectedEntity);
    if (!node) { ImGui::TextDisabled("NO OBJECT SELECTED"); ImGui::End(); return; }
    ImGui::TextDisabled("ACTIVE OBJECT  |  ENTITY %u",node->id);
    ImGui::Text("%s",node->name.c_str()); ImGui::Separator();
    if (ImGui::BeginTabBar("PropertyTabs")) {
        if (ImGui::BeginTabItem("Item")) {
            ImGui::TextDisabled("TRANSFORM");
            float pos[3]={node->local.position.x,node->local.position.y,node->local.position.z};
            if (ImGui::DragFloat3("Location",pos,0.05f,0.0f,0.0f,"%.3f")) {
                auto t=node->local; t.position={pos[0],pos[1],pos[2]}; gScene.SetEntityTransform(node->id,t);
                if(gAutoKey) gAnimation.InsertKey(node->id,gFrame,t);
            }
            float scale[3]={node->local.scale.x,node->local.scale.y,node->local.scale.z};
            if (ImGui::DragFloat3("Scale",scale,0.01f,0.001f,1000.0f,"%.3f")) {
                auto t=node->local; t.scale={scale[0],scale[1],scale[2]}; gScene.SetEntityTransform(node->id,t);
                if(gAutoKey) gAnimation.InsertKey(node->id,gFrame,t);
            }
            float qx=node->local.rotation.x,qy=node->local.rotation.y,qz=node->local.rotation.z,qw=node->local.rotation.w;
            float roll=std::atan2(2.0f*(qw*qx+qy*qz),1.0f-2.0f*(qx*qx+qy*qy));
            float sinp=2.0f*(qw*qy-qz*qx);
            float pitch=std::fabs(sinp)>=1.0f?std::copysign(1.57079632679f,sinp):std::asin(sinp);
            float yaw=std::atan2(2.0f*(qw*qz+qx*qy),1.0f-2.0f*(qy*qy+qz*qz));
            float rotation[3]={roll*57.2957795f,pitch*57.2957795f,yaw*57.2957795f};
            if(ImGui::DragFloat3("Rotation",rotation,0.5f)){
                auto t=node->local;t.rotation=NwrasQuaternion::FromEulerDegrees({rotation[0],rotation[1],rotation[2]});
                gScene.SetEntityTransform(node->id,t);if(gAutoKey)gAnimation.InsertKey(node->id,gFrame,t);
            }
            ImGui::Separator();
            ImGui::TextDisabled("ANIMATION");
            ImGui::Checkbox("Auto Key", &gAutoKey);
            ImGui::Text("Keyframes: %d", static_cast<int>(gAnimation.KeyCount(node->id)));
            if (ImGui::Button("Insert / Update Keyframe", ImVec2(-1,0)))
                gAnimation.InsertKey(node->id, gFrame, node->local);
            if (ImGui::Button("Delete Key at Current Frame", ImVec2(-1,0)))
                gAnimation.RemoveKey(node->id, gFrame);
            int interpolation=static_cast<int>(gAnimation.Interpolation(node->id));
            const char* interpolationNames[]={"Linear (Quaternion SLERP)","Step / Hold","Smooth Ease In/Out"};
            if(ImGui::Combo("Interpolation",&interpolation,interpolationNames,3) && gAnimation.KeyCount(node->id)>0)
                gAnimation.SetInterpolation(node->id,static_cast<NwrasInterpolation>(interpolation));

            if (const auto* component=gScene.MeshRenderer(node->id)) {
                bool visible=component->visible;
                if (ImGui::Checkbox("Visible",&visible)) gScene.SetMeshVisible(node->id,visible);
                const auto* mesh=gScene.MeshAsset(component->mesh);
                if (mesh) { ImGui::TextDisabled("MESH DATA"); ImGui::BulletText("Vertices: %d",static_cast<int>(mesh->vertices.size())); ImGui::BulletText("Triangles: %d",static_cast<int>(mesh->indices.size()/3)); }
                if (auto* material=gScene.Material(component->material)) {
                    ImGui::Separator(); ImGui::TextDisabled("MATERIAL");
                    ImGui::Text("%s",material->name.c_str());
                    float color[4]={material->baseColor.r,material->baseColor.g,material->baseColor.b,material->baseColor.a};
                    if(ImGui::ColorEdit4("Base Color",color)) material->baseColor={color[0],color[1],color[2],color[3]};
                    ImGui::SliderFloat("Roughness",&material->roughness,0.0f,1.0f);
                    ImGui::SliderFloat("Metallic",&material->metallic,0.0f,1.0f);
                    bool useChecker=material->baseColorTexture==gCheckerTexture && gCheckerTexture!=NWrasInvalidTexture;
                    if(ImGui::Checkbox("Checker Texture",&useChecker))
                        material->baseColorTexture=useChecker?gCheckerTexture:NWrasInvalidTexture;
                    ImGui::SetNextItemWidth(-1);
                    ImGui::InputTextWithHint("##TexturePath","Texture file path (P3/P6 PPM)",gTextureImportPath,sizeof(gTextureImportPath));
                    if(ImGui::Button("Load PPM Texture",ImVec2(-1,0))) {
                        NwrasTexture2D imported;std::string error;
                        if(NwrasLoadTexturePpm(gTextureImportPath,imported,&error)) {
                            const auto textureId=gScene.CreateTexture(imported);
                            if(textureId!=NWrasInvalidTexture) {
                                material->baseColorTexture=textureId;
                                std::snprintf(gMaterialStatus,sizeof(gMaterialStatus),"Loaded %ux%u texture",imported.width,imported.height);
                            } else std::snprintf(gMaterialStatus,sizeof(gMaterialStatus),"Texture asset limit reached");
                        } else std::snprintf(gMaterialStatus,sizeof(gMaterialStatus),"%s",error.c_str());
                    }
                    if(gMaterialStatus[0])ImGui::TextWrapped("%s",gMaterialStatus);
                } else if(ImGui::Button("Create Default Material")) {
                    if(gDefaultMaterial!=NWrasInvalidMaterial)gScene.SetMaterial(node->id,gDefaultMaterial);
                }
            }
            if (const auto* camera=gScene.Camera(node->id)) {
                ImGui::Separator(); ImGui::TextDisabled("CAMERA");
                ImGui::Text("Vertical FOV: %.1f",camera->verticalFovDegrees);
                ImGui::Text("Clip: %.2f - %.1f",camera->nearClip,camera->farClip);
                ImGui::TextUnformatted(camera->primary?"Primary camera":"Camera");
            }
            if (const auto* light=gScene.Light(node->id)) {
                ImGui::Separator(); ImGui::TextDisabled("LIGHT");
                ImGui::Text("Type: %s",light->type==NwrasLightComponent::Type::Directional?"Directional":light->type==NwrasLightComponent::Type::Spot?"Spot":"Point");
                ImGui::Text("Intensity: %.2f",light->intensity); ImGui::Text("Range: %.2f",light->range);
            }
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Tool")) { ImGui::TextUnformatted(gTools[gTool]); ImGui::BulletText("Workspace: %s",gWorkspaces[gWorkspace]); ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("View")) { ImGui::Checkbox("Show Grid",&gShowGrid); ImGui::Checkbox("Show Axes",&gShowAxes); ImGui::Checkbox("Show Overlays",&gShowOverlays); ImGui::Checkbox("Statistics",&gShowStatistics); ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
    ImGui::End();
}
void DrawTimeline() {
    if (!gShowTimeline) return;
    ImGui::Begin("Timeline");
    if (!DrawEditorTypeSelector("Timeline", &gTimelineEditor, 1)) { ImGui::End(); return; }
    ImGui::BeginChild("TimelineControls", ImVec2(0, 62), false);
    if (ImGui::SmallButton("|<")) gFrame = gTimelineStartFrame;
    ImGui::SameLine(); if (ImGui::SmallButton("<")) gFrame = std::max(gTimelineStartFrame, gFrame-1);
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button, gPlaying ? ImVec4(0.20f,0.42f,0.31f,1.0f) : ImGui::GetStyleColorVec4(ImGuiCol_Button));
    if (ImGui::Button(gPlaying ? "Pause" : "Play", ImVec2(54,0))) { if(!gPlaying){if(gPlaybackMode==2&&gFrame>=gTimelineEndFrame)gPlaybackDirection=-1;else if(gFrame<=gTimelineStartFrame)gPlaybackDirection=1;if(gPlaybackMode==1&&gFrame>=gTimelineEndFrame)gFrame=gTimelineStartFrame;gPlaying=true;}else gPlaying=false; }
    ImGui::PopStyleColor();
    ImGui::SameLine(); if (ImGui::SmallButton(">")) gFrame = std::min(gTimelineEndFrame, gFrame+1);
    ImGui::SameLine(); if (ImGui::SmallButton(">|")) gFrame = gTimelineEndFrame;
    ImGui::SameLine(); ImGui::TextDisabled("FRAME");
    ImGui::SameLine(); ImGui::SetNextItemWidth(68.0f); ImGui::InputInt("##CurrentFrame",&gFrame,1,10);
    gFrame=std::max(gTimelineStartFrame,std::min(gTimelineEndFrame,gFrame));
    ImGui::SameLine(); ImGui::TextDisabled("FPS");
    ImGui::SameLine(); ImGui::SetNextItemWidth(52.0f); ImGui::InputInt("##PlaybackFPS",&gPlaybackFps,1,5);
    gPlaybackFps=std::max(1,std::min(120,gPlaybackFps));
    ImGui::SameLine(); ImGui::SetNextItemWidth(92.0f); const char* playbackModes[]={"Loop","Once","Ping-Pong"}; ImGui::Combo("##PlaybackMode",&gPlaybackMode,playbackModes,3);
    ImGui::SameLine(); ImGui::TextDisabled("RANGE");
    ImGui::SameLine(); ImGui::SetNextItemWidth(54.0f); ImGui::InputInt("##StartFrame",&gTimelineStartFrame,1,10);
    ImGui::SameLine(); ImGui::TextUnformatted("-");
    ImGui::SameLine(); ImGui::SetNextItemWidth(54.0f); ImGui::InputInt("##EndFrame",&gTimelineEndFrame,1,10);
    gTimelineStartFrame=std::max(1,gTimelineStartFrame);gTimelineEndFrame=std::max(gTimelineStartFrame+1,gTimelineEndFrame);
    gFrame=std::max(gTimelineStartFrame,std::min(gTimelineEndFrame,gFrame));
    ImGui::SameLine(); ImGui::Checkbox("Auto Key",&gAutoKey);
    ImGui::SetNextItemWidth(190.0f); ImGui::InputText("##AnimationPath",gAnimationFilePath,sizeof(gAnimationFilePath));
    ImGui::SameLine();
    if(ImGui::SmallButton("Save Animation")){
        std::ofstream out(gAnimationFilePath,std::ios::trunc);
        if(!out||!gAnimation.Serialize(out)) ImGui::OpenPopup("AnimationSaveError");
    }
    ImGui::SameLine();
    if(ImGui::SmallButton("Load Animation")){
        std::ifstream in(gAnimationFilePath);
        if(in&&gAnimation.Deserialize(in)){
            for(auto id:gAnimation.AnimatedEntities()){NwrasCoreTransform t;if(gAnimation.Evaluate(id,gFrame,t))gScene.SetEntityTransform(id,t);}
        }else ImGui::OpenPopup("AnimationLoadError");
    }
    if(ImGui::BeginPopup("AnimationSaveError")){ImGui::TextUnformatted("Could not save animation file.");if(ImGui::Button("Close"))ImGui::CloseCurrentPopup();ImGui::EndPopup();}
    if(ImGui::BeginPopup("AnimationLoadError")){ImGui::TextUnformatted("Invalid or unreadable animation file.");if(ImGui::Button("Close"))ImGui::CloseCurrentPopup();ImGui::EndPopup();}
    ImGui::EndChild();
    ImGui::Separator();
    ImGui::BeginChild("TimelineTracks",ImVec2(0,0),false);
    const float labelWidth=132.0f,rulerHeight=30.0f,rowHeight=27.0f;
    ImDrawList* draw=ImGui::GetWindowDrawList();
    ImVec2 startPos=ImGui::GetCursorScreenPos();
    float fullWidth=std::max(120.0f,ImGui::GetContentRegionAvail().x);
    float trackWidth=std::max(80.0f,fullWidth-labelWidth);
    float frameSpan=static_cast<float>(gTimelineEndFrame-gTimelineStartFrame);
    ImVec2 trackStart(startPos.x+labelWidth,startPos.y);
    draw->AddRectFilled(startPos,ImVec2(startPos.x+fullWidth,startPos.y+rulerHeight),IM_COL32(29,32,38,255));
    draw->AddText(ImVec2(startPos.x+8,startPos.y+8),IM_COL32(151,158,170,255),"OBJECT / CHANNEL");
    for(int frame=gTimelineStartFrame;frame<=gTimelineEndFrame;){
        float x=trackStart.x+trackWidth*(static_cast<float>(frame-gTimelineStartFrame)/frameSpan);
        draw->AddLine(ImVec2(x,startPos.y+8),ImVec2(x,startPos.y+rulerHeight),IM_COL32(112,120,134,210));
        char label[20];std::snprintf(label,sizeof(label),"%d",frame);
        draw->AddText(ImVec2(x+3,startPos.y+2),IM_COL32(170,177,189,255),label);
        int step=frameSpan>500?100:frameSpan>200?50:frameSpan>80?20:10;
        if(frame>gTimelineEndFrame-step)break;frame+=step;
    }
    std::vector<NwrasEntityId> tracks=gAnimation.AnimatedEntities();
    if(gSelectedEntity!=NWrasInvalidEntity&&std::find(tracks.begin(),tracks.end(),gSelectedEntity)==tracks.end())tracks.push_back(gSelectedEntity);
    std::sort(tracks.begin(),tracks.end());
    const float rowsBottom=startPos.y+rulerHeight+rowHeight*static_cast<float>(tracks.size());
    const ImVec2 mouse=ImGui::GetIO().MousePos;
    const bool hovered=ImGui::IsWindowHovered();
    const bool inTrackArea=mouse.x>=trackStart.x&&mouse.x<=trackStart.x+trackWidth&&mouse.y>=startPos.y&&mouse.y<=rowsBottom;
    auto frameFromX=[&](float x){return std::max(gTimelineStartFrame,std::min(gTimelineEndFrame,gTimelineStartFrame+static_cast<int>(std::round((x-trackStart.x)/trackWidth*frameSpan))));};
    if(hovered&&inTrackArea&&ImGui::IsMouseClicked(0)){
        gFrame=frameFromX(mouse.x);
        gSelectedAnimationKeyEntity=NWrasInvalidEntity;gSelectedAnimationKeyFrame=-1;
        if(mouse.y>=startPos.y+rulerHeight){
            int row=static_cast<int>((mouse.y-startPos.y-rulerHeight)/rowHeight);
            if(row>=0&&row<static_cast<int>(tracks.size())){
                const auto id=tracks[static_cast<std::size_t>(row)];
                const auto* keys=gAnimation.Keys(id);
                if(keys)for(const auto& key:*keys){
                    float kx=trackStart.x+trackWidth*(static_cast<float>(key.frame-gTimelineStartFrame)/frameSpan);
                    if(std::fabs(mouse.x-kx)<=8.0f){gFrame=key.frame;gSelectedEntity=id;gSelectedAnimationKeyEntity=id;gSelectedAnimationKeyFrame=key.frame;gDraggingAnimationKey=true;break;}
                }
            }
        }
    }
    if(hovered&&ImGui::IsMouseClicked(0)&&mouse.x>=startPos.x&&mouse.x<trackStart.x&&mouse.y>=startPos.y+rulerHeight&&mouse.y<rowsBottom){
        int row=static_cast<int>((mouse.y-startPos.y-rulerHeight)/rowHeight);
        if(row>=0&&row<static_cast<int>(tracks.size()))gSelectedEntity=tracks[static_cast<std::size_t>(row)];
    }
    if(gDraggingAnimationKey&&hovered&&ImGui::IsMouseDragging(0,3.0f)&&gSelectedAnimationKeyEntity!=NWrasInvalidEntity){
        int target=frameFromX(mouse.x);
        if(target!=gSelectedAnimationKeyFrame&&gAnimation.MoveKey(gSelectedAnimationKeyEntity,gSelectedAnimationKeyFrame,target))
            gSelectedAnimationKeyFrame=target;
    }
    if(ImGui::IsMouseReleased(0))gDraggingAnimationKey=false;
    for(std::size_t row=0;row<tracks.size();++row){
        const auto id=tracks[row];const auto* node=gScene.Graph().Find(id);
        const float y=startPos.y+rulerHeight+rowHeight*static_cast<float>(row);
        const ImU32 bg=id==gSelectedEntity?IM_COL32(53,48,43,255):IM_COL32(39,43,51,255);
        draw->AddRectFilled(ImVec2(startPos.x,y),ImVec2(startPos.x+fullWidth,y+rowHeight),bg);
        draw->AddText(ImVec2(startPos.x+8,y+7),IM_COL32(205,210,219,255),node?node->name.c_str():"Missing entity");
        draw->AddLine(ImVec2(trackStart.x,y),ImVec2(trackStart.x,y+rowHeight),IM_COL32(65,71,82,150));
        const auto* keys=gAnimation.Keys(id);
        if(keys)for(const auto& key:*keys){
            if(key.frame<gTimelineStartFrame||key.frame>gTimelineEndFrame)continue;
            float x=trackStart.x+trackWidth*(static_cast<float>(key.frame-gTimelineStartFrame)/frameSpan);
            ImVec2 center(x,y+rowHeight*0.5f);
            bool selected=id==gSelectedAnimationKeyEntity&&key.frame==gSelectedAnimationKeyFrame;
            ImU32 fill=selected?IM_COL32(255,203,116,255):IM_COL32(239,153,75,255);
            draw->AddQuadFilled(ImVec2(center.x,center.y-6),ImVec2(center.x+6,center.y),ImVec2(center.x,center.y+6),ImVec2(center.x-6,center.y),fill);
            draw->AddQuad(ImVec2(center.x,center.y-6),ImVec2(center.x+6,center.y),ImVec2(center.x,center.y+6),ImVec2(center.x-6,center.y),IM_COL32(255,220,175,255),1.0f);
        }
    }
    if(gSelectedAnimationKeyEntity!=NWrasInvalidEntity){
        ImGui::SetCursorScreenPos(ImVec2(startPos.x,startPos.y+rulerHeight+rowHeight*static_cast<float>(tracks.size())+4));
        ImGui::Text("Selected key: Entity %u, Frame %d",gSelectedAnimationKeyEntity,gSelectedAnimationKeyFrame);
        ImGui::SameLine();
        if(ImGui::SmallButton("Delete Selected Key")){gAnimation.RemoveKey(gSelectedAnimationKeyEntity,gSelectedAnimationKeyFrame);gSelectedAnimationKeyEntity=NWrasInvalidEntity;gSelectedAnimationKeyFrame=-1;}
    }
    float headX=trackStart.x+trackWidth*(static_cast<float>(gFrame-gTimelineStartFrame)/frameSpan);
    draw->AddLine(ImVec2(headX,startPos.y),ImVec2(headX,rowsBottom),IM_COL32(238,91,75,255),2.0f);
    draw->AddTriangleFilled(ImVec2(headX-5,startPos.y+1),ImVec2(headX+5,startPos.y+1),ImVec2(headX,startPos.y+8),IM_COL32(238,91,75,255));
    ImGui::Dummy(ImVec2(fullWidth,rulerHeight+rowHeight*static_cast<float>(tracks.size())+28.0f));
    ImGui::EndChild();
    ImGui::End();
}
void DrawRenderSettings() {
    if (!gShowRenderSettings) return;
    ImGui::SetNextWindowSize(ImVec2(620, 470), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Render Settings", &gShowRenderSettings)) {
        ImGui::TextDisabled("HYBRID RENDER PIPELINE");
        ImGui::TextWrapped("NWras Imator is being prepared for separate real-time viewport and final-quality rendering backends.");
        ImGui::Separator();

        ImGui::Text("Viewport Renderer");
        const char* viewportNames[] = {"Legacy OpenGL UI Preview", "Google Filament (not integrated)"};
        int viewportChoice = gRenderBackends.ViewportBackend() == "filament" ? 1 : 0;
        if (ImGui::Combo("##ViewportRenderer", &viewportChoice, viewportNames, IM_ARRAYSIZE(viewportNames))) {
            if (viewportChoice == 1) gRenderBackends.SetViewportBackend("filament");
            else gRenderBackends.SetViewportBackend("legacy-opengl-preview");
        }
        ImGui::TextDisabled("Current: %s", gRenderBackends.Find(gRenderBackends.ViewportBackend())->status.c_str());

        ImGui::Spacing();
        ImGui::Text("Final Renderer");
        ImGui::Text("NWras CPU Renderer");
        ImGui::SameLine();
        ImGui::TextDisabled("(available in renderer core)");
        ImGui::TextWrapped("CPU triangle rendering with direct lighting and hard shadows. It does not require Vulkan or GPU compute, making it suitable for legacy graphics hardware. The first version is deliberately simple and is not yet a full Cycles-quality path tracer.");
        ImGui::TextWrapped("The renderer core and tests are now part of the build. The Render Image command and final-image display are still being connected to the editor.");

        ImGui::Separator();
        ImGui::TextDisabled("BACKEND REGISTRY");
        for (const auto& backend : gRenderBackends.Backends()) {
            ImGui::PushID(backend.id.c_str());
            ImGui::Text("%s", backend.name.c_str());
            ImGui::SameLine();
            ImGui::TextDisabled("[%s]", backend.status.c_str());
            ImGui::TextWrapped("%s", backend.description.c_str());
            ImGui::Spacing();
            ImGui::PopID();
        }
        ImGui::Separator();
        ImGui::TextDisabled("The current viewport remains the existing UI preview. No real 3D scene rendering or final image rendering is claimed yet.");
    }
    ImGui::End();
}

void DrawAuxiliaryWindows() {
    if (gShowPreferences) {
        ImGui::SetNextWindowSize(ImVec2(540,440),ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Preferences",&gShowPreferences)) {
            ImGui::TextDisabled("APPLICATION SETTINGS");
            ImGui::Separator();
            if (ImGui::BeginTabBar("PreferencesTabs")) {
                if (ImGui::BeginTabItem("Interface")) {
                    ImGui::TextDisabled("APPEARANCE");
                    ImGui::SliderFloat("UI Scale",&gUiScale,0.75f,1.5f,"%.2fx");
                    const char* themes[]={"Dark","Darker","High Contrast"};
                    ImGui::Combo("Theme",&gThemeChoice,themes,3);
                    ImGui::ColorEdit4("Accent Color",gUiAccentColor);
                    ImGui::Checkbox("Show tool hints",&gShowOverlays);
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("Editing")) {
                    ImGui::TextDisabled("VIEWPORT DEFAULTS");
                    ImGui::Checkbox("Show grid",&gShowGrid);
                    ImGui::Checkbox("Show axes",&gShowAxes);
                    ImGui::Checkbox("Show statistics",&gShowStatistics);
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("System")) {
                    ImGui::TextDisabled("APPLICATION");
                    ImGui::BulletText("Renderer: OpenGL");
                    ImGui::BulletText("Interface: Dear ImGui");
                    ImGui::BulletText("Language: C++");
                    ImGui::Separator();
                    ImGui::TextDisabled("Advanced performance options will appear here.");
                    ImGui::EndTabItem();
                }
                ImGui::EndTabBar();
            }
        }
        ImGui::End();
    }
    if (gShowNewProject || gShowOpenProject || gShowSaveProject) {
        const char* title=gShowNewProject?"New Project":gShowOpenProject?"Open Project":"Save Project";
        ImGui::SetNextWindowSize(ImVec2(470,340),ImGuiCond_FirstUseEver);
        if (ImGui::Begin(title)) {
            ImGui::TextDisabled("PROJECT SETUP");
            ImGui::Separator();
            ImGui::Text("Project name");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##ProjectName",gProjectName,sizeof(gProjectName));
            ImGui::Text("Project location");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputText("##ProjectDirectory",gProjectDirectory,sizeof(gProjectDirectory));
            ImGui::SetNextItemWidth(-1);
            ImGui::InputTextWithHint("##FileFilter","Filter project list...",gFileFilter,sizeof(gFileFilter));
            ImGui::BeginChild("ProjectBrowserMock",ImVec2(0,145),true);
            ImGui::TextDisabled("RECENT PROJECTS");
            ImGui::Separator();
            const char* recent[]={"Untitled Project.nwproj","Minecraft Animation.nwproj","Character Test.nwproj","Blockout Scene.nwproj"};
            for(int i=0;i<4;++i){
                if(gFileFilter[0]=='\0'||std::string(recent[i]).find(gFileFilter)!=std::string::npos)
                    if(ImGui::Selectable(recent[i],gSelectedRecentProject==i))gSelectedRecentProject=i;
            }
            ImGui::EndChild();
            ImGui::TextDisabled("nwras imator project  (*.nwproj)");
            ImGui::Separator();
            if(ImGui::Button(gShowOpenProject?"Open":gShowSaveProject?"Save":"Create",ImVec2(105,0)))
                gShowNewProject=gShowOpenProject=gShowSaveProject=false;
            ImGui::SameLine();
            if(ImGui::Button("Cancel",ImVec2(90,0)))
                gShowNewProject=gShowOpenProject=gShowSaveProject=false;
        }
        ImGui::End();
    }
    if (gShowAbout) {
        ImGui::SetNextWindowSize(ImVec2(380,250),ImGuiCond_Always);
        if (ImGui::Begin("About nwras imator",&gShowAbout)) {
            ImGui::Spacing();
            ImGui::TextColored(kAccent,"NW");
            ImGui::SameLine();
            ImGui::Text("nwras imator");
            ImGui::Separator();
            ImGui::TextWrapped("A focused workspace for planning and creating Minecraft animation projects.");
            ImGui::Spacing();
            ImGui::TextDisabled("INTERFACE PREVIEW BUILD");
            ImGui::Separator();
            ImGui::TextDisabled("C++  |  GLFW  |  OpenGL  |  Dear ImGui");
            ImGui::Spacing();
            if(ImGui::Button("Close",ImVec2(90,0)))gShowAbout=false;
        }
        ImGui::End();
    }
}
void DrawHelpWindows() {
    if (gShowShortcuts) {
        ImGui::SetNextWindowSize(ImVec2(490,410),ImGuiCond_FirstUseEver);
        if(ImGui::Begin("Keyboard Shortcuts",&gShowShortcuts)){
            ImGui::TextDisabled("KEYBOARD REFERENCE");
            ImGui::Separator();
            if(ImGui::BeginTable("ShortcutTable",2,ImGuiTableFlags_RowBg|ImGuiTableFlags_BordersInnerH|ImGuiTableFlags_SizingStretchProp)){
                ImGui::TableSetupColumn("Action",ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableSetupColumn("Shortcut",ImGuiTableColumnFlags_WidthFixed,150.0f);
                ImGui::TableHeadersRow();
                const char* actions[]={"New Project","Open Project","Save Project","Undo","Redo","Search Commands","Rename","Play / Pause","Frame Selected","Toggle Perspective"};
                const char* keys[]={"Ctrl + N","Ctrl + O","Ctrl + S","Ctrl + Z","Ctrl + Shift + Z","F3","F2","Space","Numpad .","Numpad 5"};
                for(int i=0;i<10;++i){
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);ImGui::TextUnformatted(actions[i]);
                    ImGui::TableSetColumnIndex(1);ImGui::TextDisabled("%s",keys[i]);
                }
                ImGui::EndTable();
            }
            ImGui::Spacing();
            ImGui::TextDisabled("Reference only — keyboard bindings are not active yet.");
        }
        ImGui::End();
    }
    if(gShowCommandSearch){
        ImGui::SetNextWindowSize(ImVec2(440,320),ImGuiCond_FirstUseEver);
        if(ImGui::Begin("Search Commands",&gShowCommandSearch)){
            ImGui::TextDisabled("FIND AN EDITOR OR COMMAND");
            ImGui::SetNextItemWidth(-1);
            ImGui::InputTextWithHint("##CommandSearch","Type to filter the command list...",gCommandSearch,sizeof(gCommandSearch));
            ImGui::Separator();
            const char* commands[]={"Select Tool","Move Tool","Rotate Tool","Scale Tool","Toggle Grid","Toggle Overlays","Open Preferences","Show Keyboard Shortcuts"};
            int shown=0;
            for(int i=0;i<8;++i){
                if(gCommandSearch[0]=='\0'||std::string(commands[i]).find(gCommandSearch)!=std::string::npos){
                    if(ImGui::Selectable(commands[i],false,0,ImVec2(0,26))) {}
                    ++shown;
                }
            }
            if(shown==0)ImGui::TextDisabled("No matching commands.");
            ImGui::Separator();
            ImGui::TextDisabled("Command search is a visual preview.");
        }
        ImGui::End();
    }
}
void DrawRemainingPanels() {
    if (gShowAnimationEditors) {
        ImGui::SetNextWindowSize(ImVec2(720, 360), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Animation Editors", &gShowAnimationEditors)) {
            const char* editors[] = {"Dope Sheet", "Graph Editor", "NLA Editor"};
            ImGui::SetNextItemWidth(155.0f);
            ImGui::Combo("Editor", &gAnimationEditor, editors, 3);
            ImGui::SameLine();
            ImGui::TextDisabled("ANIMATION WORKSPACE  |  UI PREVIEW");
            ImGui::Separator();
            if (gAnimationEditor == 0) {
                ImGui::TextDisabled("DOPESHEET");
                ImGui::SameLine();
                ImGui::TextDisabled("| OBJECT & TRANSFORM CHANNELS");
                ImGui::SameLine();
                ImGui::SetCursorPosX(std::max(300.0f, ImGui::GetWindowWidth() - 115.0f));
                ImGui::TextDisabled("1 — 250");
                const float labelWidth = 158.0f;
                const float rowHeight = 29.0f;
                const char* names[] = {"Camera", "Character", "    Location", "    Rotation", "    Scale", "Environment"};
                const int keyPattern[][5] = {
                    {1, 0, 1, 0, 1}, {1, 1, 0, 1, 1}, {1, 0, 1, 0, 1},
                    {0, 1, 0, 1, 0}, {1, 0, 0, 1, 0}, {1, 0, 1, 0, 1}
                };
                if (ImGui::BeginChild("DopeSheetCanvas", ImVec2(0, 0), true)) {
                    ImVec2 origin = ImGui::GetCursorScreenPos();
                    float totalWidth = ImGui::GetContentRegionAvail().x;
                    float keysWidth = std::max(100.0f, totalWidth - labelWidth);
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    const float rulerH = 28.0f;
                    dl->AddRectFilled(origin, ImVec2(origin.x + totalWidth, origin.y + rulerH), IM_COL32(29, 33, 40, 255));
                    dl->AddText(ImVec2(origin.x + 8, origin.y + 8), IM_COL32(150, 158, 171, 255), "CHANNEL");
                    for (int f = 0; f <= 250; f += 10) {
                        float x = origin.x + labelWidth + keysWidth * (f / 250.0f);
                        bool major = f % 50 == 0;
                        dl->AddLine(ImVec2(x, origin.y + (major ? 8.0f : 17.0f)),
                                    ImVec2(x, origin.y + rulerH),
                                    major ? IM_COL32(115, 124, 139, 220) : IM_COL32(73, 81, 94, 150));
                        if (major) {
                            char label[12];
                            std::snprintf(label, sizeof(label), "%d", f);
                            dl->AddText(ImVec2(x + 3, origin.y + 2), IM_COL32(174, 181, 193, 255), label);
                        }
                    }
                    for (int row = 0; row < 6; ++row) {
                        float y = origin.y + rulerH + row * rowHeight;
                        ImU32 bg = row % 2 ? IM_COL32(35, 39, 47, 255) : IM_COL32(40, 44, 52, 255);
                        dl->AddRectFilled(ImVec2(origin.x, y), ImVec2(origin.x + totalWidth, y + rowHeight), bg);
                        dl->AddText(ImVec2(origin.x + 9, y + 8),
                                    row >= 2 && row <= 4 ? IM_COL32(161, 171, 185, 255) : IM_COL32(218, 222, 230, 255),
                                    names[row]);
                        dl->AddLine(ImVec2(origin.x + labelWidth, y),
                                    ImVec2(origin.x + labelWidth, y + rowHeight), IM_COL32(72, 79, 91, 180));
                        for (int f = 0; f <= 250; f += 25) {
                            float x = origin.x + labelWidth + keysWidth * (f / 250.0f);
                            dl->AddLine(ImVec2(x, y), ImVec2(x, y + rowHeight), IM_COL32(67, 74, 86, 125));
                        }
                        for (int k = 0; k < 5; ++k) {
                            if (!keyPattern[row][k]) continue;
                            float x = origin.x + labelWidth + keysWidth * (0.08f + k * 0.19f);
                            ImVec2 center(x, y + rowHeight * 0.5f);
                            float radius = row == 1 ? 6.5f : 5.6f;
                            ImU32 fill = row == 1 ? IM_COL32(247, 190, 91, 255) : IM_COL32(218, 155, 68, 255);
                            dl->AddQuadFilled(ImVec2(center.x, center.y-radius), ImVec2(center.x+radius, center.y),
                                              ImVec2(center.x, center.y+radius), ImVec2(center.x-radius, center.y), fill);
                            dl->AddQuad(ImVec2(center.x, center.y-radius), ImVec2(center.x+radius, center.y),
                                        ImVec2(center.x, center.y+radius), ImVec2(center.x-radius, center.y),
                                        IM_COL32(255, 224, 166, 255), 1.0f);
                        }
                    }
                    float headX = origin.x + labelWidth + keysWidth * (static_cast<float>(gFrame) / 250.0f);
                    float bottom = origin.y + rulerH + 6 * rowHeight;
                    dl->AddLine(ImVec2(headX, origin.y), ImVec2(headX, bottom), IM_COL32(238, 91, 75, 255), 2.0f);
                    dl->AddTriangleFilled(ImVec2(headX-5, origin.y+1), ImVec2(headX+5, origin.y+1),
                                          ImVec2(headX, origin.y+8), IM_COL32(238, 91, 75, 255));
                    ImGui::Dummy(ImVec2(totalWidth, rulerH + 6 * rowHeight));
                }
                ImGui::EndChild();
            } else if (gAnimationEditor == 1) {
                ImGui::TextDisabled("F-CURVE EDITOR");
                ImGui::SameLine();
                ImGui::TextDisabled("| LOCATION X — PREVIEW CURVE");
                ImGui::BeginChild("GraphEditorCanvas", ImVec2(0, 0), true);
                ImVec2 p = ImGui::GetCursorScreenPos();
                ImVec2 avail = ImGui::GetContentRegionAvail();
                ImDrawList* dl = ImGui::GetWindowDrawList();
                float w = std::max(120.0f, avail.x);
                float h = std::max(100.0f, avail.y);
                dl->AddRectFilled(p, ImVec2(p.x+w, p.y+h), IM_COL32(28, 32, 39, 255));
                for (int i = 0; i <= 10; ++i) {
                    float x = p.x + w * i / 10.0f;
                    dl->AddLine(ImVec2(x, p.y), ImVec2(x, p.y+h), i % 2 == 0 ? IM_COL32(78, 86, 99, 170) : IM_COL32(55, 62, 74, 120));
                    if (i % 2 == 0) {
                        char label[12]; std::snprintf(label, sizeof(label), "%d", i * 25);
                        dl->AddText(ImVec2(x+3, p.y+h-17), IM_COL32(143, 152, 166, 255), label);
                    }
                }
                for (int i = 0; i <= 8; ++i) {
                    float y = p.y + h * i / 8.0f;
                    dl->AddLine(ImVec2(p.x, y), ImVec2(p.x+w, y), IM_COL32(65, 73, 85, 130));
                }
                dl->AddLine(ImVec2(p.x+12, p.y+h-22), ImVec2(p.x+w-8, p.y+h-22), IM_COL32(139, 148, 162, 220), 1.2f);
                dl->AddLine(ImVec2(p.x+12, p.y+8), ImVec2(p.x+12, p.y+h-22), IM_COL32(139, 148, 162, 220), 1.2f);
                ImVec2 points[4] = {
                    ImVec2(p.x+w*0.10f, p.y+h*0.76f),
                    ImVec2(p.x+w*0.36f, p.y+h*0.22f),
                    ImVec2(p.x+w*0.68f, p.y+h*0.82f),
                    ImVec2(p.x+w*0.91f, p.y+h*0.30f)
                };
                for (int i = 0; i < 3; ++i) {
                    ImVec2 c1(points[i].x+(points[i+1].x-points[i].x)*0.34f, points[i].y);
                    ImVec2 c2(points[i].x+(points[i+1].x-points[i].x)*0.68f, points[i+1].y);
                    dl->AddBezierCubic(points[i], c1, c2, points[i+1], IM_COL32(105, 183, 225, 255), 2.5f, 32);
                    dl->AddLine(points[i], c1, IM_COL32(105, 145, 177, 170), 1.0f);
                    dl->AddLine(points[i+1], c2, IM_COL32(105, 145, 177, 170), 1.0f);
                    dl->AddCircleFilled(c1, 3.0f, IM_COL32(130, 190, 224, 255));
                    dl->AddCircleFilled(c2, 3.0f, IM_COL32(130, 190, 224, 255));
                    dl->AddCircleFilled(points[i], 5.0f, IM_COL32(241, 183, 83, 255));
                    dl->AddCircle(points[i], 5.0f, IM_COL32(255, 225, 164, 255), 0, 1.2f);
                }
                dl->AddCircleFilled(points[3], 5.0f, IM_COL32(241, 183, 83, 255));
                dl->AddCircle(points[3], 5.0f, IM_COL32(255, 225, 164, 255), 0, 1.2f);
                ImGui::Dummy(avail);
                ImGui::EndChild();
            } else {
                ImGui::TextDisabled("NONLINEAR ANIMATION / STRIPS");
                ImGui::SameLine();
                ImGui::TextDisabled("| ACTION TRACKS");
                ImGui::BeginChild("NlaEditorCanvas", ImVec2(0, 0), true);
                ImVec2 origin = ImGui::GetCursorScreenPos();
                float fullWidth = ImGui::GetContentRegionAvail().x;
                ImDrawList* dl = ImGui::GetWindowDrawList();
                const float nameWidth = 155.0f;
                const float trackHeight = 47.0f;
                const char* tracks[] = {"Character Action", "Camera Movement", "Secondary Motion", "Facial Animation"};
                const float starts[] = {0.04f, 0.22f, 0.12f, 0.56f};
                const float lengths[] = {0.52f, 0.60f, 0.34f, 0.31f};
                const ImU32 colors[] = {IM_COL32(72, 119, 157, 255), IM_COL32(112, 91, 153, 255),
                                        IM_COL32(67, 130, 111, 255), IM_COL32(157, 111, 69, 255)};
                for (int i = 0; i < 4; ++i) {
                    float y = origin.y + i * trackHeight;
                    dl->AddRectFilled(ImVec2(origin.x, y), ImVec2(origin.x+fullWidth, y+trackHeight-1),
                                      i%2 ? IM_COL32(35, 39, 47, 255) : IM_COL32(40, 44, 52, 255));
                    dl->AddText(ImVec2(origin.x+8, y+17), IM_COL32(211, 216, 225, 255), tracks[i]);
                    float x1 = origin.x + nameWidth + (fullWidth-nameWidth)*starts[i];
                    float x2 = x1 + (fullWidth-nameWidth)*lengths[i];
                    dl->AddRectFilled(ImVec2(x1, y+8), ImVec2(x2, y+trackHeight-8), colors[i], 4.0f);
                    dl->AddRect(ImVec2(x1, y+8), ImVec2(x2, y+trackHeight-8), IM_COL32(205, 220, 235, 150), 4.0f);
                    dl->AddText(ImVec2(x1+9, y+17), IM_COL32(245, 247, 250, 255), i == 0 ? "Walk Cycle" : i == 1 ? "Camera Pan" : i == 2 ? "Follow Through" : "Expression");
                    dl->AddLine(ImVec2(origin.x+nameWidth, y), ImVec2(origin.x+nameWidth, y+trackHeight), IM_COL32(77, 84, 97, 180));
                }
                ImGui::Dummy(ImVec2(fullWidth, trackHeight*4));
                ImGui::EndChild();
            }
            ImGui::Separator();
            ImGui::TextDisabled("Illustrative editor layout only. Keyframes and curves are not editable yet.");
        }
        ImGui::End();
    }

    if (gShowColorPicker) {
        ImGui::SetNextWindowSize(ImVec2(350, 390), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Color Picker", &gShowColorPicker)) {
            ImGui::TextDisabled("INTERFACE ACCENT COLOR");
            ImGui::ColorPicker4("##AccentColor", gUiAccentColor, ImGuiColorEditFlags_DisplayRGB | ImGuiColorEditFlags_AlphaBar);
            ImGui::Separator();
            ImGui::TextDisabled("Preview");
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(gUiAccentColor[0], gUiAccentColor[1], gUiAccentColor[2], gUiAccentColor[3]));
            ImGui::Button("Accent Preview", ImVec2(-1, 30));
            ImGui::PopStyleColor();
            if (ImGui::Button("Close")) gShowColorPicker = false;
        }
        ImGui::End();
    }

    if (gShowLayoutManager) {
        ImGui::SetNextWindowSize(ImVec2(430, 300), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Workspace Layouts", &gShowLayoutManager)) {
            ImGui::TextDisabled("LAYOUT PRESETS");
            const char* presets[] = {"Default", "Animation Focus", "Modeling Focus", "Compact"};
            ImGui::SetNextItemWidth(-1);
            ImGui::Combo("Preset", &gLayoutPreset, presets, 4);
            ImGui::Separator();
            ImGui::Text("Visible panels");
            ImGui::Checkbox("Toolbar", &gShowToolbar);
            ImGui::Checkbox("Outliner", &gShowOutliner);
            ImGui::Checkbox("Properties", &gShowProperties);
            ImGui::Checkbox("Timeline", &gShowTimeline);
            ImGui::Checkbox("Status Bar", &gShowStatusBar);
            ImGui::Separator();
            ImGui::TextWrapped("Drag editor tabs to dock, split or move areas. Resize borders freely. Your current docking arrangement is saved automatically between launches.");
            ImGui::TextDisabled("Use Window > Save Workspace Layout to export a layout file.");
            if (ImGui::Button("Close")) gShowLayoutManager = false;
        }
        ImGui::End();
    }

    if (gShowConfirmDialog) {
        ImGui::OpenPopup("Confirm Action");
        gShowConfirmDialog = false;
    }
    if (ImGui::BeginPopupModal("Confirm Action", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextWrapped("This is a preview confirmation dialog. No project data will be changed.");
        ImGui::Separator();
        if (ImGui::Button("Confirm", ImVec2(110, 0))) {
            gPendingAction = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(110, 0))) {
            gPendingAction = 0;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}


void DrawInterfaceFinishing() {
    if(gShowNotifications){
        ImGui::SetNextWindowSize(ImVec2(400,270),ImGuiCond_FirstUseEver);
        if(ImGui::Begin("Notifications",&gShowNotifications)){
            ImGui::TextDisabled("ACTIVITY CENTER");
            ImGui::Separator();
            ImGui::TextColored(ImVec4(0.45f,0.78f,0.58f,1.0f),"READY");
            ImGui::TextWrapped("The interface workspace is ready for further development.");
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.88f,0.68f,0.34f,1.0f),"PREVIEW MODE");
            ImGui::TextWrapped("Project operations, rendering and animation editing are not implemented yet.");
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::TextDisabled("No background tasks are running.");
            if(ImGui::Button("Clear Preview Messages")) {}
        }
        ImGui::End();
    }
    if(gShowEditorReference){
        ImGui::SetNextWindowSize(ImVec2(460,330),ImGuiCond_FirstUseEver);
        if(ImGui::Begin("Editor Type Reference",&gShowEditorReference)){
            ImGui::TextDisabled("AVAILABLE EDITOR PANELS");
            ImGui::Separator();
            if(ImGui::BeginTable("EditorReferenceTable",2,ImGuiTableFlags_RowBg|ImGuiTableFlags_BordersInnerH|ImGuiTableFlags_SizingStretchProp)){
                ImGui::TableSetupColumn("Editor",ImGuiTableColumnFlags_WidthFixed,145.0f);
                ImGui::TableSetupColumn("Purpose",ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();
                const char* names[]={"3D Viewport","Timeline","Dope Sheet","Graph Editor","NLA Editor","Outliner","Properties","Image Editor","Text Editor"};
                const char* purposes[]={"Scene preview","Frame navigation","Keyframe overview","Animation curves","Action tracks","Scene hierarchy","Object settings","Image preview","Text workspace"};
                for(int i=0;i<9;++i){
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);ImGui::TextUnformatted(names[i]);
                    ImGui::TableSetColumnIndex(1);ImGui::TextUnformatted(purposes[i]);
                }
                ImGui::EndTable();
            }
            ImGui::Spacing();
            ImGui::TextDisabled("Editor descriptions are informational previews.");
        }
        ImGui::End();
    }
}

void DrawPluginManager() {
    static int pendingExtension = -1;
    static char packageFolder[512] = "";
    if (!gShowPluginManager) return;
    ImGui::SetNextWindowSize(ImVec2(650, 430), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Extension Manager", &gShowPluginManager)) {
        ImGui::TextDisabled("LOCAL EXTENSIONS  |  NATIVE ABI V1");
        ImGui::SameLine();
        if (ImGui::Button("Rescan")) gPluginManager.Scan();
        ImGui::Separator();
        ImGui::TextDisabled("INSTALL LOCAL PACKAGE");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##ExtensionPackageFolder", "Path to extension folder containing manifest.json", packageFolder, sizeof(packageFolder));
        if (ImGui::Button("Install from Folder")) { if (gPluginManager.InstallFromFolder(packageFolder)) packageFolder[0] = 0; }
        ImGui::SameLine();
        if (ImGui::Button("Clear")) packageFolder[0] = 0;
        ImGui::TextDisabled("Local installer. Online catalog and downloads are not connected yet.");
        ImGui::Separator();
        ImGui::TextWrapped("Place each extension in plugins/<folder>/ with a manifest.json. Native C++ and Rust shared libraries can be loaded; Python entries are detected but require a Python runtime that is not included yet.");
        ImGui::Spacing();
        const auto& items = gPluginManager.Plugins();
        if (items.empty()) ImGui::TextDisabled("No extensions found. Scan the plugins folder for extension manifests.");
        int uninstallExtension = -1;
        for (std::size_t i = 0; i < items.size(); ++i) {
            const auto& p = items[i];
            ImGui::PushID(static_cast<int>(i));
            ImGui::BeginGroup();
            ImGui::Text("%s  (%s)", p.name.c_str(), p.version.c_str());
            ImGui::TextDisabled("%s  |  %s  |  %s", p.id.c_str(), p.language.c_str(), p.author.c_str());
            if (!p.description.empty()) ImGui::TextWrapped("%s", p.description.c_str());
            ImGui::TextDisabled("%s", p.status.c_str());
            ImGui::TextDisabled("Location: %s", p.folder.c_str());
            ImGui::EndGroup();
            ImGui::SameLine();
            if (p.loaded) {
                if (ImGui::Button("Disable")) gPluginManager.Unload(i);
            } else {
                ImGui::BeginDisabled(p.status == "Invalid manifest" || p.status == "Unsupported language" || p.status == "Python runtime not integrated" || p.status == "Duplicate extension ID");
                if (ImGui::Button("Enable")) { pendingExtension = static_cast<int>(i); ImGui::OpenPopup("Confirm Extension Load"); }
                ImGui::EndDisabled();
            }
            if (p.folder.find(".nwras-imator") != std::string::npos) {
                ImGui::SameLine();
                if (ImGui::Button("Uninstall")) uninstallExtension = static_cast<int>(i);
            }
            ImGui::Separator();
            ImGui::PopID();
        }
        if (uninstallExtension >= 0) gPluginManager.Uninstall(static_cast<std::size_t>(uninstallExtension));
        if (ImGui::BeginPopupModal("Confirm Extension Load", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
            if (pendingExtension >= 0 && static_cast<std::size_t>(pendingExtension) < items.size()) {
                const auto& candidate = items[static_cast<std::size_t>(pendingExtension)];
                ImGui::Text("Load extension %s?", candidate.name.c_str());
                ImGui::TextWrapped("Publisher: %s\\nVersion: %s\\nLocation: %s", candidate.author.c_str(), candidate.version.c_str(), candidate.folder.c_str());
                ImGui::Separator();
                ImGui::TextWrapped("Declared permissions are informational only in this version. Native extensions run in-process and can access files, network, and other resources allowed to this application. Only continue if you trust this publisher and binary.");
                if (ImGui::Button("Load extension", ImVec2(150, 0))) { gPluginManager.Load(static_cast<std::size_t>(pendingExtension)); pendingExtension = -1; ImGui::CloseCurrentPopup(); }
                ImGui::SameLine();
                if (ImGui::Button("Cancel", ImVec2(100, 0))) { pendingExtension = -1; ImGui::CloseCurrentPopup(); }
            } else { pendingExtension = -1; ImGui::CloseCurrentPopup(); }
            ImGui::EndPopup();
        }
        if (!gPluginManager.LastError().empty()) {
            ImGui::TextColored(ImVec4(1.0f, 0.42f, 0.35f, 1.0f), "%s", gPluginManager.LastError().c_str());
        }
        ImGui::Spacing();
        ImGui::TextDisabled("Warning: native extensions execute inside this process with full user permissions; loading them is not sandboxed.");
    }
    ImGui::End();
}

void DrawStatusBar() {
    if (!gShowStatusBar) return;
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x, vp->WorkPos.y + vp->WorkSize.y - 25.0f));
    ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, 25.0f));
    ImGui::Begin("Status Bar", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoScrollbar);
    ImGui::TextColored(kAccent, "NW");
    ImGui::SameLine();
    ImGui::TextDisabled("Ready");
    ImGui::SameLine();
    ImGui::TextDisabled("|  %s", gWorkspaces[gWorkspace]);
    ImGui::SameLine();
    ImGui::TextDisabled("|  %s", gObjects[gSelectedObject]);
    ImGui::SameLine();
    ImGui::SetCursorPosX(std::max(220.0f, ImGui::GetWindowWidth() - 150.0f));
    ImGui::TextDisabled("FRAME  %03d / 250", gFrame);
    ImGui::End();
}
}

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    GLFWwindow* window = glfwCreateWindow(1440, 900, "nwras imator", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.IniFilename = "nwras-imator.ini"; // Persist docked areas, splits, sizes and window positions between launches.
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ApplyTheme();
    gPluginManager.Scan();
    InitializeDefaultScene();
    gPluginManager.SetRuntimeContext(&gScene, &gSelectedEntity, &gFrame, &gPlaying, &gTimelineStartFrame, &gTimelineEndFrame);
    LoadEditorAreaTypes();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        static int appliedTheme = -1;
        static float appliedAccent[4] = {-1.0f, -1.0f, -1.0f, -1.0f};
        bool themeChanged = appliedTheme != gThemeChoice;
        for (int i = 0; i < 4; ++i)
            themeChanged = themeChanged || std::fabs(appliedAccent[i] - gUiAccentColor[i]) > 0.0001f;
        if (themeChanged) {
            ApplyTheme();
            appliedTheme = gThemeChoice;
            for (int i = 0; i < 4; ++i) appliedAccent[i] = gUiAccentColor[i];
        }
        io.FontGlobalScale = gUiScale;
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        DrawTopBar();
        ImGuiID dockspaceId = ImGui::GetID("NWrasMainDockspace");
        ImGui::DockSpaceOverViewport(dockspaceId, ImGui::GetMainViewport());
        SetupDockLayout();

        DrawToolbar();
        DrawViewport();
        DrawOutliner();
        DrawProperties();
        DrawTimeline();
        {
            static double playbackAccumulator = 0.0;
            static double lastPlaybackTime = glfwGetTime();
            static int lastEvaluatedFrame = -1;
            const double now = glfwGetTime();
            const double elapsed = std::max(0.0, std::min(0.25, now - lastPlaybackTime));
            lastPlaybackTime = now;
            if (gPlaying) {
                playbackAccumulator += elapsed;
                const double frameDuration = 1.0 / static_cast<double>(gPlaybackFps);
                while (playbackAccumulator >= frameDuration) {
                    playbackAccumulator -= frameDuration;
                    if(gPlaybackMode==0){
                        ++gFrame;if(gFrame>gTimelineEndFrame)gFrame=gTimelineStartFrame;
                    }else if(gPlaybackMode==1){
                        if(gFrame<gTimelineEndFrame)++gFrame;
                        else{gFrame=gTimelineEndFrame;gPlaying=false;playbackAccumulator=0.0;}
                    }else{
                        gFrame+=gPlaybackDirection;
                        if(gFrame>gTimelineEndFrame){gPlaybackDirection=-1;gFrame=std::max(gTimelineStartFrame,gTimelineEndFrame-1);}
                        else if(gFrame<gTimelineStartFrame){gPlaybackDirection=1;gFrame=std::min(gTimelineEndFrame,gTimelineStartFrame+1);}
                    }
                }
            } else playbackAccumulator = 0.0;
            if (lastEvaluatedFrame != gFrame || gPlaying) {
                for (const auto entity : gAnimation.AnimatedEntities()) {
                    auto* node = gScene.Graph().Find(entity);
                    NwrasCoreTransform value;
                    if (node && gAnimation.Evaluate(entity, gFrame, value))
                        gScene.SetEntityTransform(entity, value);
                }
                lastEvaluatedFrame = gFrame;
            }
        }
        DrawRenderSettings();
        DrawAuxiliaryWindows();
        DrawHelpWindows();
        DrawRemainingPanels();
        DrawInterfaceFinishing();
        DrawPluginManager();
        gPluginManager.DrawRegisteredUI();
        DrawStatusBar();

        ImGui::Render();
        int displayW = 0, displayH = 0;
        glfwGetFramebufferSize(window, &displayW, &displayH);
        glViewport(0, 0, displayW, displayH);
        glClearColor(kBackground.x, kBackground.y, kBackground.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    if (gViewportTexture != 0) glDeleteTextures(1, &gViewportTexture);
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}