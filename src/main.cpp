#include <cstdio>
#include <string>

#include <GLFW/glfw3.h>
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

namespace {
constexpr ImVec4 kBackground(0.105f, 0.112f, 0.125f, 1.0f);
constexpr ImVec4 kPanel(0.145f, 0.153f, 0.169f, 1.0f);
constexpr ImVec4 kPanelDark(0.090f, 0.096f, 0.108f, 1.0f);
constexpr ImVec4 kAccent(0.91f, 0.39f, 0.16f, 1.0f);

void ApplyTheme() {
    ImGui::StyleColorsDark();
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 4.0f;
    s.ChildRounding = 4.0f;
    s.FrameRounding = 3.0f;
    s.PopupRounding = 4.0f;
    s.ScrollbarRounding = 6.0f;
    s.GrabRounding = 3.0f;
    s.WindowBorderSize = 1.0f;
    s.FrameBorderSize = 0.0f;
    s.ItemSpacing = ImVec2(7.0f, 5.0f);
    s.WindowPadding = ImVec2(8.0f, 7.0f);

    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg] = kBackground;
    c[ImGuiCol_ChildBg] = kPanelDark;
    c[ImGuiCol_TitleBg] = kPanelDark;
    c[ImGuiCol_TitleBgActive] = kPanel;
    c[ImGuiCol_MenuBarBg] = kPanelDark;
    c[ImGuiCol_Header] = ImVec4(0.28f, 0.30f, 0.34f, 1.0f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.35f, 0.37f, 0.41f, 1.0f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.40f, 0.42f, 0.46f, 1.0f);
    c[ImGuiCol_Button] = ImVec4(0.22f, 0.24f, 0.27f, 1.0f);
    c[ImGuiCol_ButtonHovered] = ImVec4(0.31f, 0.33f, 0.37f, 1.0f);
    c[ImGuiCol_ButtonActive] = kAccent;
    c[ImGuiCol_FrameBg] = ImVec4(0.19f, 0.20f, 0.23f, 1.0f);
    c[ImGuiCol_Tab] = kPanelDark;
    c[ImGuiCol_TabHovered] = ImVec4(0.34f, 0.35f, 0.39f, 1.0f);
    c[ImGuiCol_TabSelected] = kPanel;
    c[ImGuiCol_CheckMark] = kAccent;
    c[ImGuiCol_SliderGrab] = kAccent;
    c[ImGuiCol_Separator] = ImVec4(0.24f, 0.25f, 0.28f, 1.0f);
}

void DrawTopBar() {
    ImGui::BeginMainMenuBar();
    ImGui::TextColored(kAccent, "NW");
    ImGui::SameLine();
    ImGui::TextUnformatted("NWras Imator");
    ImGui::Separator();
    if (ImGui::BeginMenu("File")) { ImGui::MenuItem("New"); ImGui::MenuItem("Open"); ImGui::MenuItem("Save"); ImGui::EndMenu(); }
    if (ImGui::BeginMenu("Edit")) { ImGui::MenuItem("Preferences"); ImGui::EndMenu(); }
    if (ImGui::BeginMenu("View")) { ImGui::MenuItem("Toggle Sidebar"); ImGui::EndMenu(); }
    ImGui::SameLine(ImGui::GetWindowWidth() - 190.0f);
    ImGui::TextDisabled("SCENE  |  STARTUP");
    ImGui::EndMainMenuBar();
}

void DrawToolbar() {
    ImGui::BeginChild("Toolbar", ImVec2(48, 0), true);
    const char* tools[] = { "Select", "Move", "Rotate", "Scale", "Transform" };
    for (int i = 0; i < 5; ++i) {
        ImGui::PushID(i);
        if (ImGui::Button(tools[i], ImVec2(-1, 34))) {}
        ImGui::PopID();
    }
    ImGui::EndChild();
}

void DrawViewport() {
    ImGui::BeginChild("Viewport", ImVec2(0, 0), true, ImGuiWindowFlags_NoScrollbar);
    ImGui::TextDisabled("3D VIEWPORT");
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 150.0f);
    ImGui::TextDisabled("User Perspective");
    ImGui::Separator();

    ImVec2 p = ImGui::GetCursorScreenPos();
    ImVec2 size = ImGui::GetContentRegionAvail();
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y), IM_COL32(37, 40, 47, 255));

    const float cx = p.x + size.x * 0.5f;
    const float cy = p.y + size.y * 0.56f;
    const float span = (size.x < size.y ? size.x : size.y) * 0.48f;
    for (int i = -10; i <= 10; ++i) {
        float t = static_cast<float>(i) / 10.0f;
        ImU32 col = i == 0 ? IM_COL32(100, 125, 145, 190) : IM_COL32(67, 73, 83, 150);
        draw->AddLine(ImVec2(cx - span, cy + t * span * 0.34f), ImVec2(cx + span, cy + t * span * 0.34f), col);
        draw->AddLine(ImVec2(cx + t * span, cy - span * 0.30f), ImVec2(cx + t * span, cy + span * 0.30f), col);
    }
    draw->AddLine(ImVec2(cx, cy), ImVec2(cx + 58, cy), IM_COL32(205, 78, 72, 255), 2.0f);
    draw->AddLine(ImVec2(cx, cy), ImVec2(cx, cy - 58), IM_COL32(90, 175, 112, 255), 2.0f);
    draw->AddCircleFilled(ImVec2(cx, cy), 3.5f, IM_COL32(225, 225, 230, 255));
    ImGui::Dummy(size);
    ImGui::EndChild();
}

void DrawOutliner() {
    ImGui::BeginChild("Outliner", ImVec2(0, 190), true);
    ImGui::TextUnformatted("OUTLINER");
    ImGui::SameLine(ImGui::GetWindowWidth() - 25.0f);
    ImGui::TextDisabled("...");
    ImGui::Separator();
    ImGui::SetNextItemOpen(true, ImGuiCond_Always);
    if (ImGui::TreeNode("Scene Collection")) {
        ImGui::BulletText("Collection");
        ImGui::TreePop();
    }
    ImGui::EndChild();
}

void DrawProperties() {
    ImGui::BeginChild("Properties", ImVec2(0, 0), true);
    ImGui::TextUnformatted("PROPERTIES");
    ImGui::Separator();
    ImGui::TextDisabled("No object selected");
    ImGui::EndChild();
}

void DrawTimeline() {
    ImGui::BeginChild("Timeline", ImVec2(0, 145), true);
    ImGui::TextUnformatted("TIMELINE");
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 180.0f);
    ImGui::TextDisabled("Start  1     End  250");
    ImGui::Separator();
    ImGui::TextDisabled("Playback controls");
    ImGui::SameLine();
    ImGui::Button("|<"); ImGui::SameLine();
    ImGui::Button("<"); ImGui::SameLine();
    ImGui::Button("Play"); ImGui::SameLine();
    ImGui::Button(">"); ImGui::SameLine();
    ImGui::Button(">|");
    ImGui::Spacing();
    ImGui::TextDisabled("  1          25          50          75         100         125         150");
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 a = ImGui::GetCursorScreenPos();
    float w = ImGui::GetContentRegionAvail().x;
    draw->AddLine(ImVec2(a.x, a.y + 8), ImVec2(a.x + w, a.y + 8), IM_COL32(85, 90, 100, 255));
    draw->AddLine(ImVec2(a.x + w * 0.22f, a.y - 5), ImVec2(a.x + w * 0.22f, a.y + 20), IM_COL32(230, 95, 70, 255), 2.0f);
    ImGui::Dummy(ImVec2(1, 22));
    ImGui::EndChild();
}
}

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    GLFWwindow* window = glfwCreateWindow(1280, 800, "NWras Imator", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ApplyTheme();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());
        DrawTopBar();

        ImGuiViewport* vp = ImGui::GetMainViewport();
        ImGui::SetNextWindowPos(vp->WorkPos);
        ImGui::SetNextWindowSize(vp->WorkSize);
        ImGui::SetNextWindowViewport(vp->ID);
        ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus |
            ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoBackground;
        ImGui::Begin("Editor Layout", nullptr, flags);
        ImGui::BeginChild("MainRow", ImVec2(0, -155), false);
        DrawToolbar();
        ImGui::SameLine();
        ImGui::BeginChild("CenterColumn", ImVec2(-310, 0), false);
        DrawViewport();
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("RightColumn", ImVec2(0, 0), false);
        DrawOutliner();
        DrawProperties();
        ImGui::EndChild();
        ImGui::EndChild();
        DrawTimeline();
        ImGui::End();
        
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(kBackground.x, kBackground.y, kBackground.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
