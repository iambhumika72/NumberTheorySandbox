/*
 * File    : include/theme.h
 * Purpose : Complete color palette, per-module accent colors, and ApplyTheme()
 *           which configures the global ImGui style for Number Theory Sandbox.
 * Author  : [Author Placeholder]
 */

#pragma once

#include "imgui.h"

// ─────────────────────────────────────────────────────────────────────────────
//  Color Palette
// ─────────────────────────────────────────────────────────────────────────────
namespace Theme
{
    // ── Backgrounds ──────────────────────────────────────────────────────────
    constexpr ImVec4 BG_DARK    = {0.08f, 0.09f, 0.11f, 1.0f};  // main window
    constexpr ImVec4 BG_PANEL   = {0.11f, 0.13f, 0.16f, 1.0f};  // content panels
    constexpr ImVec4 BG_SIDEBAR = {0.07f, 0.08f, 0.10f, 1.0f};  // sidebar
    constexpr ImVec4 BG_CARD    = {0.14f, 0.16f, 0.20f, 1.0f};  // cards / sub-panels
    constexpr ImVec4 BG_INPUT   = {0.12f, 0.14f, 0.18f, 1.0f};  // input fields

    // ── Per-module accent colors ──────────────────────────────────────────────
    constexpr ImVec4 ACCENT_SIEVE  = {0.27f, 0.73f, 0.93f, 1.0f};  // cyan-blue
    constexpr ImVec4 ACCENT_BINEXP = {0.56f, 0.86f, 0.43f, 1.0f};  // green
    constexpr ImVec4 ACCENT_XOR    = {0.93f, 0.65f, 0.27f, 1.0f};  // amber
    constexpr ImVec4 ACCENT_MODINV = {0.78f, 0.47f, 0.93f, 1.0f};  // purple
    constexpr ImVec4 ACCENT_BITS   = {0.93f, 0.38f, 0.38f, 1.0f};  // red-coral

    // ── State / semantic colors ───────────────────────────────────────────────
    constexpr ImVec4 COLOR_PRIME     = {0.27f, 0.73f, 0.93f, 1.0f}; // confirmed prime
    constexpr ImVec4 COLOR_COMPOSITE = {0.22f, 0.24f, 0.29f, 1.0f}; // composite (dark)
    constexpr ImVec4 COLOR_ACTIVE    = {0.96f, 0.84f, 0.25f, 1.0f}; // current / scanning
    constexpr ImVec4 COLOR_MARKED    = {0.93f, 0.38f, 0.38f, 1.0f}; // being eliminated
    constexpr ImVec4 COLOR_SUCCESS   = {0.30f, 0.80f, 0.40f, 1.0f}; // verified / correct
    constexpr ImVec4 COLOR_ERROR     = {0.90f, 0.30f, 0.30f, 1.0f}; // error / invalid
    constexpr ImVec4 COLOR_WARN      = {0.93f, 0.72f, 0.20f, 1.0f}; // warning
    constexpr ImVec4 COLOR_TEXT_MAIN = {0.88f, 0.90f, 0.92f, 1.0f}; // primary text
    constexpr ImVec4 COLOR_TEXT_DIM  = {0.48f, 0.52f, 0.58f, 1.0f}; // secondary / label
    constexpr ImVec4 COLOR_BORDER    = {0.22f, 0.25f, 0.30f, 1.0f}; // subtle border

    // ── Bit colors ───────────────────────────────────────────────────────────
    constexpr ImVec4 BIT_ON  = {0.25f, 0.85f, 0.45f, 1.0f}; // bright green
    constexpr ImVec4 BIT_OFF = {0.16f, 0.18f, 0.22f, 1.0f}; // near-black

    // ── Helpers ──────────────────────────────────────────────────────────────

    /// Return the accent color for module index 0..4.
    inline ImVec4 ModuleAccent(int idx)
    {
        constexpr ImVec4 accents[5] = {
            ACCENT_SIEVE, ACCENT_BINEXP, ACCENT_XOR, ACCENT_MODINV, ACCENT_BITS
        };
        return (idx >= 0 && idx < 5) ? accents[idx] : ACCENT_SIEVE;
    }

    /// Dim a color to `factor` of its original brightness.
    inline ImVec4 Dim(ImVec4 c, float factor)
    {
        return {c.x * factor, c.y * factor, c.z * factor, c.w};
    }

    /// Same color with a different alpha.
    inline ImVec4 WithAlpha(ImVec4 c, float a)
    {
        return {c.x, c.y, c.z, a};
    }

    /// Convert to ImU32 (rgba packed).
    inline ImU32 U32(ImVec4 c)
    {
        return ImGui::ColorConvertFloat4ToU32(c);
    }

    /// U32 with overridden alpha (0..1).
    inline ImU32 U32A(ImVec4 c, float a)
    {
        c.w = a;
        return ImGui::ColorConvertFloat4ToU32(c);
    }

    // ─────────────────────────────────────────────────────────────────────────
    //  ApplyTheme() — call once after ImGui context is created
    // ─────────────────────────────────────────────────────────────────────────
    inline void ApplyTheme()
    {
        ImGuiStyle& s = ImGui::GetStyle();

        // ── Shape / geometry ─────────────────────────────────────────────────
        s.WindowRounding    = 10.0f;
        s.ChildRounding     = 8.0f;
        s.FrameRounding     = 7.0f;
        s.GrabRounding      = 7.0f;
        s.PopupRounding     = 7.0f;
        s.ScrollbarRounding = 9.0f;
        s.TabRounding       = 6.0f;

        // ── Spacing ───────────────────────────────────────────────────────────
        s.FramePadding    = ImVec2(10.0f, 6.0f);
        s.ItemSpacing     = ImVec2(10.0f, 8.0f);
        s.ItemInnerSpacing = ImVec2(6.0f, 6.0f);
        s.WindowPadding   = ImVec2(16.0f, 14.0f);
        s.IndentSpacing   = 20.0f;
        s.ScrollbarSize   = 10.0f;
        s.GrabMinSize     = 10.0f;

        // ── Colors ────────────────────────────────────────────────────────────
        ImVec4* c = s.Colors;

        c[ImGuiCol_WindowBg]          = BG_PANEL;
        c[ImGuiCol_ChildBg]           = BG_CARD;
        c[ImGuiCol_PopupBg]           = {0.12f, 0.14f, 0.18f, 0.98f};
        c[ImGuiCol_Border]            = WithAlpha(COLOR_BORDER, 0.60f);
        c[ImGuiCol_BorderShadow]      = {0,0,0,0};
        c[ImGuiCol_FrameBg]           = BG_INPUT;
        c[ImGuiCol_FrameBgHovered]    = {0.18f, 0.21f, 0.26f, 1.0f};
        c[ImGuiCol_FrameBgActive]     = {0.22f, 0.25f, 0.31f, 1.0f};
        c[ImGuiCol_TitleBg]           = {0.09f, 0.10f, 0.13f, 1.0f};
        c[ImGuiCol_TitleBgActive]     = {0.10f, 0.12f, 0.15f, 1.0f};
        c[ImGuiCol_TitleBgCollapsed]  = {0.08f, 0.09f, 0.11f, 0.75f};
        c[ImGuiCol_MenuBarBg]         = {0.09f, 0.10f, 0.13f, 1.0f};
        c[ImGuiCol_ScrollbarBg]       = {0.07f, 0.08f, 0.10f, 0.60f};
        c[ImGuiCol_ScrollbarGrab]     = {0.25f, 0.28f, 0.34f, 1.0f};
        c[ImGuiCol_ScrollbarGrabHov]  = {0.32f, 0.36f, 0.43f, 1.0f};
        c[ImGuiCol_ScrollbarGrabAct]  = {0.40f, 0.45f, 0.53f, 1.0f};
        c[ImGuiCol_CheckMark]         = ACCENT_SIEVE;
        c[ImGuiCol_SliderGrab]        = Dim(ACCENT_SIEVE, 0.80f);
        c[ImGuiCol_SliderGrabActive]  = ACCENT_SIEVE;
        c[ImGuiCol_Button]            = {0.18f, 0.21f, 0.26f, 1.0f};
        c[ImGuiCol_ButtonHovered]     = {0.25f, 0.29f, 0.36f, 1.0f};
        c[ImGuiCol_ButtonActive]      = {0.30f, 0.35f, 0.43f, 1.0f};
        c[ImGuiCol_Header]            = WithAlpha(ACCENT_SIEVE, 0.20f);
        c[ImGuiCol_HeaderHovered]     = WithAlpha(ACCENT_SIEVE, 0.32f);
        c[ImGuiCol_HeaderActive]      = WithAlpha(ACCENT_SIEVE, 0.50f);
        c[ImGuiCol_Separator]         = WithAlpha(COLOR_BORDER, 0.50f);
        c[ImGuiCol_SeparatorHovered]  = WithAlpha(ACCENT_SIEVE, 0.60f);
        c[ImGuiCol_SeparatorActive]   = ACCENT_SIEVE;
        c[ImGuiCol_ResizeGrip]        = WithAlpha(ACCENT_SIEVE, 0.20f);
        c[ImGuiCol_ResizeGripHovered] = WithAlpha(ACCENT_SIEVE, 0.50f);
        c[ImGuiCol_ResizeGripActive]  = ACCENT_SIEVE;
        c[ImGuiCol_Tab]               = {0.13f, 0.15f, 0.19f, 1.0f};
        c[ImGuiCol_TabHovered]        = WithAlpha(ACCENT_SIEVE, 0.40f);
        c[ImGuiCol_TabActive]         = WithAlpha(ACCENT_SIEVE, 0.60f);
        c[ImGuiCol_TabUnfocused]      = {0.10f, 0.12f, 0.15f, 1.0f};
        c[ImGuiCol_TabUnfocusedActive]= {0.15f, 0.18f, 0.22f, 1.0f};
        c[ImGuiCol_PlotLines]         = ACCENT_SIEVE;
        c[ImGuiCol_PlotLinesHovered]  = COLOR_ACTIVE;
        c[ImGuiCol_PlotHistogram]     = ACCENT_BINEXP;
        c[ImGuiCol_PlotHistogramHov]  = COLOR_ACTIVE;
        c[ImGuiCol_TableHeaderBg]     = {0.13f, 0.15f, 0.19f, 1.0f};
        c[ImGuiCol_TableBorderStrong] = WithAlpha(COLOR_BORDER, 0.70f);
        c[ImGuiCol_TableBorderLight]  = WithAlpha(COLOR_BORDER, 0.35f);
        c[ImGuiCol_TableRowBg]        = {0,0,0,0};
        c[ImGuiCol_TableRowBgAlt]     = {1,1,1, 0.04f};
        c[ImGuiCol_TextSelectedBg]    = WithAlpha(ACCENT_SIEVE, 0.35f);
        c[ImGuiCol_DragDropTarget]    = COLOR_ACTIVE;
        c[ImGuiCol_NavHighlight]      = ACCENT_SIEVE;
        c[ImGuiCol_Text]              = COLOR_TEXT_MAIN;
        c[ImGuiCol_TextDisabled]      = COLOR_TEXT_DIM;
        c[ImGuiCol_ModalWindowDimBg]  = {0.05f, 0.05f, 0.07f, 0.65f};
    }

} // namespace Theme
