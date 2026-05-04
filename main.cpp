/*
 * File    : main.cpp
 * Purpose : Entry point — GLFW + OpenGL context, ImGui init, main render loop,
 *           animated sidebar navigation, and module panel transitions.
 * Author  : [Author Placeholder]
 */

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>

#include "theme.h"
#include "animator.h"
#include "utils.h"

#include "sieve.h"
#include "binary_exp.h"
#include "xor_prefix.h"
#include "mod_inverse.h"
#include "bit_playground.h"

#include <cstdio>
#include <cstring>
#include <string>

// ─────────────────────────────────────────────────────────────────────────────
//  Module state
// ─────────────────────────────────────────────────────────────────────────────
enum class ActiveModule { Sieve, BinaryExp, XorPrefix, ModInverse, BitPlayground };
static ActiveModule currentModule = ActiveModule::Sieve;
static ActiveModule pendingModule = ActiveModule::Sieve;

// Fade transition
static AnimatedFloat g_panelAlpha;
static bool g_fading = false;

// ─────────────────────────────────────────────────────────────────────────────
//  GLFW error callback
// ─────────────────────────────────────────────────────────────────────────────
static void glfw_error_callback(int error, const char* description)
{
    fprintf(stderr, "GLFW Error %d: %s\n", error, description);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Sidebar
// ─────────────────────────────────────────────────────────────────────────────
struct NavItem
{
    const char*  label;
    const char*  shortLabel;
    ActiveModule mod;
    ImVec4       accent;
    AnimatedFloat hoverAlpha;  // 0..1 fade for hover background
};

static NavItem g_navItems[5] = {
    {"Sieve of\nEratosthenes", "Sieve",   ActiveModule::Sieve,    Theme::ACCENT_SIEVE,  {}},
    {"Binary\nExponentiation", "BinExp",  ActiveModule::BinaryExp,Theme::ACCENT_BINEXP, {}},
    {"XOR Prefix\nArray",      "XOR",     ActiveModule::XorPrefix, Theme::ACCENT_XOR,   {}},
    {"Modular\nInverse",       "ModInv",  ActiveModule::ModInverse,Theme::ACCENT_MODINV,{}},
    {"Bit\nPlayground",        "Bits",    ActiveModule::BitPlayground,Theme::ACCENT_BITS,{}},
};

static void RenderSidebar(float sidebarW, float windowH, float dt, int fps)
{
    ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(sidebarW, windowH), ImGuiCond_Always);

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove     | ImGuiWindowFlags_NoScrollbar |
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoBringToFrontOnFocus;

    ImGui::PushStyleColor(ImGuiCol_WindowBg, Theme::BG_SIDEBAR);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("##Sidebar", nullptr, flags);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos();

    // ── Logo ─────────────────────────────────────────────────────────────────
    float logoH = 72.0f;
    dl->AddRectFilled(wp, ImVec2(wp.x + sidebarW, wp.y + logoH),
        Theme::U32A(Theme::ACCENT_SIEVE, 0.08f));

    ImGui::SetCursorPos(ImVec2(14, 12));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::ACCENT_SIEVE);
    ImGui::SetWindowFontScale(1.15f);
    ImGui::Text("{ NTS }");
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
    ImGui::SetCursorPosX(14);
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::COLOR_TEXT_DIM);
    ImGui::TextUnformatted("Number Theory");
    ImGui::SetCursorPosX(14);
    ImGui::TextUnformatted("Sandbox");
    ImGui::PopStyleColor();

    ImGui::SetCursorPosY(logoH + 8.0f);
    ImGui::PushStyleColor(ImGuiCol_Separator, Theme::U32A(Theme::COLOR_BORDER, 0.4f) ? ImVec4{} : Theme::WithAlpha(Theme::COLOR_BORDER, 0.4f));
    ImGui::Separator();
    ImGui::PopStyleColor();
    ImGui::Spacing();

    // ── Nav buttons ───────────────────────────────────────────────────────────
    for (int i = 0; i < 5; ++i)
    {
        NavItem& item = g_navItems[i];
        bool active = (currentModule == item.mod);
        bool hovered = false;

        float btnH = 52.0f;
        ImVec2 btnPos = ImGui::GetCursorScreenPos();

        // Hover detection
        ImVec2 btnMin = btnPos;
        ImVec2 btnMax = ImVec2(btnPos.x + sidebarW, btnPos.y + btnH);
        hovered = ImGui::IsMouseHoveringRect(btnMin, btnMax);

        // Animate hover alpha
        item.hoverAlpha.SetTarget(hovered ? 1.0f : 0.0f);
        item.hoverAlpha.Update(12.0f, dt);

        // Hover background
        if (item.hoverAlpha.Get() > 0.01f)
        {
            ImVec4 hoverBg = Theme::WithAlpha(item.accent, 0.08f * item.hoverAlpha.Get());
            dl->AddRectFilled(btnMin, btnMax, Theme::U32(hoverBg));
        }

        // Active background
        if (active)
        {
            ImVec4 activeBg = Theme::WithAlpha(item.accent, 0.14f);
            dl->AddRectFilled(btnMin, btnMax, Theme::U32(activeBg));
            // Left accent bar
            dl->AddRectFilled(btnMin, ImVec2(btnMin.x + 4.0f, btnMax.y),
                Theme::U32(item.accent));
        }

        // Colored dot
        ImVec2 dotCenter = ImVec2(btnMin.x + 18.0f, btnMin.y + btnH * 0.5f);
        dl->AddCircleFilled(dotCenter, 4.0f, Theme::U32A(item.accent, active ? 1.0f : 0.45f));

        // Label
        ImGui::SetCursorPos(ImVec2(30.0f, ImGui::GetCursorPosY() + 7.0f));
        ImGui::PushStyleColor(ImGuiCol_Text,
            active ? item.accent : Theme::WithAlpha(Theme::COLOR_TEXT_MAIN, 0.75f));
        ImGui::TextUnformatted(item.label);
        ImGui::PopStyleColor();

        // Click detection
        if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !active)
        {
            pendingModule = item.mod;
            g_fading = true;
            g_panelAlpha.SetTarget(0.0f);
        }

        ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 7.0f + btnH - 14.0f + 4.0f);
        ImGui::Spacing();
    }

    // ── Footer: FPS ───────────────────────────────────────────────────────────
    ImGui::SetCursorPosY(windowH - 28.0f);
    dl->AddLine(ImVec2(wp.x, wp.y + windowH - 32.0f),
                ImVec2(wp.x + sidebarW, wp.y + windowH - 32.0f),
                Theme::U32A(Theme::COLOR_BORDER, 0.35f));
    ImGui::SetCursorPosX(14.0f);
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::COLOR_TEXT_DIM);
    ImGui::Text("%d FPS", fps);
    ImGui::PopStyleColor();

    ImGui::End();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Module panel
// ─────────────────────────────────────────────────────────────────────────────
static void RenderMainPanel(float sidebarW, float windowW, float windowH, float dt)
{
    ImGui::SetNextWindowPos(ImVec2(sidebarW, 0), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(windowW - sidebarW, windowH), ImGuiCond_Always);

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove     | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus;

    float alpha = g_panelAlpha.Get();

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, Theme::BG_PANEL);
    ImGui::Begin("##MainPanel", nullptr, flags);
    ImGui::PopStyleColor();

    switch (currentModule)
    {
        case ActiveModule::Sieve:         Sieve_Render(dt);         break;
        case ActiveModule::BinaryExp:     BinaryExp_Render(dt);     break;
        case ActiveModule::XorPrefix:     XorPrefix_Render(dt);     break;
        case ActiveModule::ModInverse:    ModInverse_Render(dt);    break;
        case ActiveModule::BitPlayground: BitPlayground_Render(dt); break;
    }

    ImGui::End();
    ImGui::PopStyleVar();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Global keyboard shortcuts
// ─────────────────────────────────────────────────────────────────────────────
static void HandleKeyboardShortcuts()
{
    if (ImGui::GetIO().WantCaptureKeyboard) return;

    auto switchTo = [](ActiveModule m) {
        if (currentModule != m) {
            pendingModule = m;
            g_fading = true;
            g_panelAlpha.SetTarget(0.0f);
        }
    };

    if (ImGui::IsKeyPressed(ImGuiKey_1, false)) switchTo(ActiveModule::Sieve);
    if (ImGui::IsKeyPressed(ImGuiKey_2, false)) switchTo(ActiveModule::BinaryExp);
    if (ImGui::IsKeyPressed(ImGuiKey_3, false)) switchTo(ActiveModule::XorPrefix);
    if (ImGui::IsKeyPressed(ImGuiKey_4, false)) switchTo(ActiveModule::ModInverse);
    if (ImGui::IsKeyPressed(ImGuiKey_5, false)) switchTo(ActiveModule::BitPlayground);
}

// ─────────────────────────────────────────────────────────────────────────────
//  main()
// ─────────────────────────────────────────────────────────────────────────────
int main()
{
    glfwSetErrorCallback(glfw_error_callback);
    if (!glfwInit()) return 1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    const int WIN_W = 1280, WIN_H = 780;
    GLFWwindow* window = glfwCreateWindow(WIN_W, WIN_H, "Number Theory Sandbox", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    // ── Dear ImGui ────────────────────────────────────────────────────────────
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Font: try JetBrainsMono, fall back gracefully
    ImFont* fontMain = nullptr;
    {
        ImFontConfig cfg;
        cfg.OversampleH = 2; cfg.OversampleV = 2;
        fontMain = io.Fonts->AddFontFromFileTTF("fonts/JetBrainsMono-Regular.ttf", 15.0f, &cfg);
        if (!fontMain)
            fontMain = io.Fonts->AddFontDefault();
    }
    io.FontDefault = fontMain;

    Theme::ApplyTheme();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // Initial fade-in
    g_panelAlpha.SetImmediate(0.0f);
    g_panelAlpha.SetTarget(1.0f);

    double lastTime  = glfwGetTime();
    int    frameCount = 0;
    int    fps        = 60;

    // ── Render loop ───────────────────────────────────────────────────────────
    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        double now = glfwGetTime();
        float  dt  = (float)(now - lastTime > 0.1 ? 0.1 : now - lastTime);
        lastTime   = now;

        ++frameCount;
        static double fpsTimer = 0.0;
        fpsTimer += dt;
        if (fpsTimer >= 1.0) { fps = frameCount; frameCount = 0; fpsTimer = 0.0; }

        // Update title
        char title[128];
        snprintf(title, sizeof(title), "Number Theory Sandbox | %d FPS", fps);
        glfwSetWindowTitle(window, title);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        int fb_w, fb_h;
        glfwGetFramebufferSize(window, &fb_w, &fb_h);
        const float W = (float)fb_w;
        const float H = (float)fb_h;
        const float SIDEBAR_W = 210.0f;

        // ── Fade transition logic ─────────────────────────────────────────────
        g_panelAlpha.Update(10.0f, dt);

        if (g_fading)
        {
            if (g_panelAlpha.NearTarget() && g_panelAlpha.Get() < 0.1f)
            {
                // Switch module and fade back in
                if (currentModule != pendingModule)
                {
                    switch (currentModule)
                    {
                        case ActiveModule::Sieve:         Sieve_Reset();         break;
                        case ActiveModule::BinaryExp:     BinaryExp_Reset();     break;
                        case ActiveModule::XorPrefix:     XorPrefix_Reset();     break;
                        case ActiveModule::ModInverse:    ModInverse_Reset();    break;
                        case ActiveModule::BitPlayground: BitPlayground_Reset(); break;
                    }
                    currentModule = pendingModule;
                }
                g_panelAlpha.SetTarget(1.0f);
                g_fading = false;
            }
        }

        HandleKeyboardShortcuts();

        // ── Draw ──────────────────────────────────────────────────────────────
        RenderSidebar(SIDEBAR_W, H, dt, fps);
        RenderMainPanel(SIDEBAR_W, W, H, dt);

        ImGui::Render();
        glViewport(0, 0, fb_w, fb_h);
        glClearColor(Theme::BG_DARK.x, Theme::BG_DARK.y, Theme::BG_DARK.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    // ── Cleanup ───────────────────────────────────────────────────────────────
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
