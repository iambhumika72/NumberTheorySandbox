/*
 * File    : modules/sieve.cpp
 * Purpose : Sieve of Eratosthenes — animated grid visualization
 */

#include "imgui.h"
#include "sieve.h"
#include "theme.h"
#include "animator.h"
#include "utils.h"

#include <vector>
#include <string>
#include <cmath>

// ── Persistent state ─────────────────────────────────────────────────────────
static int   s_N          = 100;
static bool  s_computed   = false;
static bool  s_autoPlay   = false;
static float s_autoTimer  = 0.0f;
static float s_autoSpeed  = 1.0f;   // steps per second

static std::vector<bool> s_isPrime;
static std::vector<int>  s_primes;

// Step-mode
static std::vector<int>  s_sievePrimes; // primes whose multiples we'll mark
static int  s_stepIdx     = 0;
static bool s_stepDone    = false;
static int  s_highlightP  = -1;        // prime currently being eliminated

// Cell animation array (for grid up to 200 cells)
static std::vector<CellAnim> s_cells;
static int   s_animN      = 0;         // N for which cells were built

// Complexity badge slide
static AnimatedFloat s_badgeSlide;
static AnimatedFloat s_badgeAlpha;
static bool          s_badgeInited = false;

static std::string s_errorMsg;

// ── Helpers ──────────────────────────────────────────────────────────────────
static ImVec4 CellColor(int i)
{
    if (i < 2) return Theme::BG_CARD;
    if (i == s_highlightP) return Theme::WithAlpha(Theme::ACCENT_SIEVE, 0.9f);
    if (s_highlightP > 0 && i > s_highlightP && i % s_highlightP == 0 && !s_isPrime[i])
        return Theme::COLOR_MARKED;
    return s_isPrime[i] ? Theme::COLOR_PRIME : Theme::COLOR_COMPOSITE;
}

static void RebuildCells(int N)
{
    s_animN = N;
    s_cells.resize(N + 1);
    for (int i = 0; i <= N; ++i)
        s_cells[i].Reset(CellColor(i));
}

static void RunFullSieve(int N)
{
    s_isPrime.assign(N + 1, true);
    if (N >= 0) s_isPrime[0] = false;
    if (N >= 1) s_isPrime[1] = false;
    for (int p = 2; (long long)p * p <= N; ++p)
        if (s_isPrime[p])
            for (int m = p * p; m <= N; m += p)
                s_isPrime[m] = false;
    s_primes.clear();
    for (int i = 2; i <= N; ++i)
        if (s_isPrime[i]) s_primes.push_back(i);
}

static void InitStepMode(int N)
{
    s_isPrime.assign(N + 1, true);
    if (N >= 0) s_isPrime[0] = false;
    if (N >= 1) s_isPrime[1] = false;
    s_sievePrimes.clear();
    for (int p = 2; (long long)p * p <= N; ++p)
        s_sievePrimes.push_back(p);
    s_primes.clear();
    s_stepIdx    = 0;
    s_stepDone   = false;
    s_highlightP = -1;
    if (N <= 200) RebuildCells(N);
}

static void DoStep()
{
    if (s_stepDone) return;
    if (s_stepIdx >= (int)s_sievePrimes.size())
    {
        s_stepDone   = true;
        s_highlightP = -1;
        s_primes.clear();
        for (int i = 2; i <= s_N; ++i)
            if (s_isPrime[i]) s_primes.push_back(i);
        return;
    }
    int p = s_sievePrimes[s_stepIdx];
    s_highlightP = p;
    for (int m = p * p; m <= s_N; m += p)
    {
        s_isPrime[m] = false;
        if (s_N <= 200 && m < (int)s_cells.size())
        {
            s_cells[m].bg.SetTarget(Theme::COLOR_COMPOSITE);
            s_cells[m].Flash(0.3f);
        }
    }
    if (s_N <= 200 && p < (int)s_cells.size())
        s_cells[p].bg.SetTarget(Theme::WithAlpha(Theme::ACCENT_SIEVE, 0.9f));
    ++s_stepIdx;

    s_primes.clear();
    for (int i = 2; i <= s_N; ++i)
        if (s_isPrime[i]) s_primes.push_back(i);
}

// ── Public interface ─────────────────────────────────────────────────────────
void Sieve_Reset()
{
    s_computed   = false;
    s_autoPlay   = false;
    s_autoTimer  = 0.0f;
    s_stepIdx    = 0;
    s_stepDone   = false;
    s_highlightP = -1;
    s_isPrime.clear();
    s_primes.clear();
    s_sievePrimes.clear();
    s_cells.clear();
    s_animN      = 0;
    s_errorMsg.clear();
    s_badgeInited = false;
    s_badgeSlide.SetImmediate(60.0f);
    s_badgeAlpha.SetImmediate(0.0f);
}

void Sieve_Render(float dt)
{
    // Badge slide-in on first render
    if (!s_badgeInited)
    {
        s_badgeSlide.SetImmediate(60.0f);  s_badgeSlide.SetTarget(0.0f);
        s_badgeAlpha.SetImmediate(0.0f);   s_badgeAlpha.SetTarget(1.0f);
        s_badgeInited = true;
    }
    s_badgeSlide.Update(8.0f, dt);
    s_badgeAlpha.Update(8.0f, dt);

    // Update cell animations
    for (auto& c : s_cells) c.Update(dt);

    // Auto-play
    if (s_autoPlay && s_computed && !s_stepDone)
    {
        s_autoTimer += dt;
        float interval = 1.0f / s_autoSpeed;
        if (s_autoTimer >= interval) { s_autoTimer = 0.0f; DoStep(); }
    }

    // ── Module header ─────────────────────────────────────────────────────────
    ImDrawList* dl  = ImGui::GetWindowDrawList();
    ImVec2      wp  = ImGui::GetWindowPos();
    float       ww  = ImGui::GetWindowWidth();

    // Header background strip
    float hdrH = 70.0f;
    dl->AddRectFilled(wp, ImVec2(wp.x + ww, wp.y + hdrH),
        Theme::U32A(Theme::ACCENT_SIEVE, 0.07f));
    // Bottom border line
    dl->AddLine(ImVec2(wp.x, wp.y + hdrH - 1),
                ImVec2(wp.x + ww, wp.y + hdrH - 1),
                Theme::U32A(Theme::ACCENT_SIEVE, 0.50f), 2.0f);

    ImGui::SetCursorPos(ImVec2(16, 12));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::ACCENT_SIEVE);
    ImGui::SetWindowFontScale(1.30f);
    ImGui::Text("Sieve of Eratosthenes");
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
    ImGui::SetCursorPos(ImVec2(16, 40));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::COLOR_TEXT_DIM);
    ImGui::TextUnformatted("Find all primes up to N using progressive elimination");
    ImGui::PopStyleColor();

    // Complexity badge (slides in from right)
    {
        const char* badge = "O(N log log N)";
        ImVec2 ts  = ImGui::CalcTextSize(badge);
        float bw   = ts.x + 20.0f, bh = 22.0f;
        float bx   = wp.x + ww - bw - 16.0f - s_badgeSlide.Get();
        float by   = wp.y + 24.0f;
        float ba   = s_badgeAlpha.Get();
        dl->AddRectFilled(ImVec2(bx, by), ImVec2(bx+bw, by+bh),
            Theme::U32A(Theme::ACCENT_SIEVE, 0.18f * ba), 11.0f);
        dl->AddRect(ImVec2(bx, by), ImVec2(bx+bw, by+bh),
            Theme::U32A(Theme::ACCENT_SIEVE, 0.60f * ba), 11.0f, 0, 1.5f);
        dl->AddText(ImVec2(bx + 10.0f, by + (bh - ts.y)*0.5f),
            Theme::U32A(Theme::ACCENT_SIEVE, ba), badge);
    }

    ImGui::SetCursorPosY(hdrH + 12.0f);
    ImGui::SetCursorPosX(16.0f);

    // ── Slider ────────────────────────────────────────────────────────────────
    ImGui::Text("N =");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(300.0f);
    if (ImGui::SliderInt("##N", &s_N, 10, 200))
    {
        // Reset on slider change
        s_computed = false; s_autoPlay = false; s_stepDone = false;
        s_highlightP = -1; s_cells.clear(); s_isPrime.clear(); s_primes.clear();
    }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::ACCENT_SIEVE);
    ImGui::Text("(visualization mode)");
    ImGui::PopStyleColor();

    // ── Controls ──────────────────────────────────────────────────────────────
    ImGui::Spacing();
    // Run
    ImGui::PushStyleColor(ImGuiCol_Button,        Theme::U32(Theme::Dim(Theme::ACCENT_SIEVE, 0.25f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,  Theme::U32(Theme::Dim(Theme::ACCENT_SIEVE, 0.40f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,   Theme::U32(Theme::ACCENT_SIEVE));
    if (ImGui::Button("  Run  ", ImVec2(0, 0)))
    {
        s_N = s_N < 2 ? 2 : s_N;
        RunFullSieve(s_N);
        RebuildCells(s_N);
        // Color cells immediately
        for (int i = 0; i <= s_N; ++i)
            s_cells[i].bg.SetTarget(s_isPrime[i] ? Theme::COLOR_PRIME : Theme::COLOR_COMPOSITE);
        s_computed = true; s_stepDone = true; s_autoPlay = false;
    }
    ImGui::PopStyleColor(3);
    ImGui::SameLine();

    // Step
    ImGui::PushStyleColor(ImGuiCol_Button,        Theme::U32(Theme::BG_CARD));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,  Theme::U32(Theme::Dim(Theme::ACCENT_SIEVE, 0.20f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,   Theme::U32(Theme::Dim(Theme::ACCENT_SIEVE, 0.35f)));
    if (ImGui::Button("  Step  "))
    {
        if (!s_computed) { InitStepMode(s_N); s_computed = true; }
        DoStep();
        s_autoPlay = false;
    }
    ImGui::SameLine();
    // Auto
    ImVec4 autoBtnCol = s_autoPlay ? Theme::ACCENT_SIEVE : Theme::BG_CARD;
    ImGui::PushStyleColor(ImGuiCol_Button, Theme::U32(autoBtnCol));
    if (ImGui::Button(s_autoPlay ? "  Pause  " : "  Auto  "))
    {
        if (!s_computed) { InitStepMode(s_N); s_computed = true; }
        s_autoPlay = !s_autoPlay;
    }
    ImGui::PopStyleColor(4);
    ImGui::SameLine();
    // Speed
    ImGui::SetNextItemWidth(100.0f);
    ImGui::SliderFloat("Speed", &s_autoSpeed, 0.5f, 8.0f, "%.1fx");
    ImGui::SameLine();
    if (ImGui::Button("  Reset  ")) Sieve_Reset();

    // ── Status bar ────────────────────────────────────────────────────────────
    if (s_computed)
    {
        ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::COLOR_TEXT_DIM);
        if (!s_stepDone && s_stepIdx < (int)s_sievePrimes.size())
        {
            ImGui::Text("Scanning: p = %d  |  Step %d / %d  |  Found: %d primes so far",
                s_highlightP, s_stepIdx, (int)s_sievePrimes.size(), (int)s_primes.size());
        }
        else
        {
            ImGui::TextColored(Theme::COLOR_SUCCESS,
                "Done  |  Found %d primes up to %d", (int)s_primes.size(), s_N);
        }
        ImGui::PopStyleColor();
    }

    // ── Grid ──────────────────────────────────────────────────────────────────
    ImGui::Spacing();
    ImGui::BeginChild("##SieveGrid", ImVec2(0, 240), true);
    if (s_computed && !s_cells.empty())
    {
        ImDrawList* gdl = ImGui::GetWindowDrawList();
        ImVec2 orig     = ImGui::GetCursorScreenPos();
        const int COLS  = 20;
        const float SZ  = 30.0f, GAP = 4.0f, STEP = SZ + GAP;

        for (int i = 2; i <= s_animN && i < (int)s_cells.size(); ++i)
        {
            int row = (i - 2) / COLS, col = (i - 2) % COLS;
            float x = orig.x + col * STEP;
            float y = orig.y + row * STEP;

            ImVec4 bg = s_cells[i].bg.Get();

            // Pulse for primes and active prime
            if (s_isPrime[i] && i != s_highlightP)
            {
                float pulse = Pulse(1.2f) * 0.15f;
                bg = LerpColor(bg, Theme::WithAlpha(Theme::ACCENT_SIEVE, 1.0f), pulse);
            }
            if (i == s_highlightP)
                bg = LerpColor(bg, ImVec4(1,1,1,1), Pulse(3.0f) * 0.3f);

            ImU32 bgU = Theme::U32(bg);
            gdl->AddRectFilled(ImVec2(x,y), ImVec2(x+SZ, y+SZ), bgU, 5.0f);

            char lbl[8]; snprintf(lbl, sizeof(lbl), "%d", i);
            ImVec2 ts = ImGui::CalcTextSize(lbl);
            ImU32 tc = (s_isPrime[i] || i == s_highlightP)
                ? IM_COL32(230,240,255,255) : IM_COL32(100,105,115,255);
            gdl->AddText(ImVec2(x+(SZ-ts.x)*0.5f, y+(SZ-ts.y)*0.5f), tc, lbl);
        }

        int rows = (s_animN - 1) / COLS + 1;
        ImGui::Dummy(ImVec2((float)COLS * STEP, (float)rows * STEP + 4.0f));
    }
    else if (!s_computed)
    {
        ImGui::SetCursorPos(ImVec2(16, 10));
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::COLOR_TEXT_DIM);
        ImGui::TextUnformatted("Press Run, Step, or Auto to begin visualization...");
        ImGui::PopStyleColor();
    }
    ImGui::EndChild();

    // ── Legend ────────────────────────────────────────────────────────────────
    ImGui::Spacing();
    auto Dot = [&](ImVec4 col, const char* label) {
        ImVec2 p = ImGui::GetCursorScreenPos();
        dl->AddCircleFilled(ImVec2(p.x+6, p.y+7), 5.0f, Theme::U32(col));
        ImGui::Dummy(ImVec2(16, 14)); ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::COLOR_TEXT_DIM);
        ImGui::TextUnformatted(label); ImGui::PopStyleColor(); ImGui::SameLine();
        ImGui::Text("   ");  ImGui::SameLine();
    };
    Dot(Theme::COLOR_PRIME,     "Prime");
    Dot(Theme::COLOR_COMPOSITE, "Composite");
    Dot(Theme::COLOR_MARKED,    "Eliminated");
    Dot(Theme::COLOR_ACTIVE,    "Current p");
    ImGui::NewLine();

    // ── Prime list ────────────────────────────────────────────────────────────
    if (!s_primes.empty())
    {
        ImGui::Spacing();
        ImGui::TextColored(Theme::ACCENT_SIEVE, "Primes found: %d", (int)s_primes.size());
        ImGui::BeginChild("##PrimeList", ImVec2(0, 70), true);
        std::string line;
        int cnt = 0;
        for (int p : s_primes)
        {
            if (!line.empty()) line += "  ";
            line += std::to_string(p);
            if (++cnt % 25 == 0) { ImGui::TextUnformatted(line.c_str()); line.clear(); }
        }
        if (!line.empty()) ImGui::TextUnformatted(line.c_str());
        ImGui::EndChild();
    }

    // ── Complexity comparison ─────────────────────────────────────────────────
    ImGui::Spacing();
    if (ImGui::TreeNode("Complexity Analysis"))
    {
        double n    = (double)s_N;
        double nll  = n * log(log(n > 2 ? n : 3));
        double n2   = n * n;
        double spdp = n2 / nll;
        ImGui::Columns(3, "cplx", true);
        ImGui::TextColored(Theme::ACCENT_SIEVE, "This Algorithm");
        ImGui::Text("O(N log log N)");
        ImGui::Text("~%.0f ops", nll);
        ImGui::NextColumn();
        ImGui::TextColored(Theme::COLOR_ERROR, "Brute O(N²)");
        ImGui::Text("~%.0f ops", n2);
        ImGui::NextColumn();
        ImGui::TextColored(Theme::COLOR_SUCCESS, "Speedup");
        ImGui::Text("%.1fx faster", spdp);
        ImGui::Columns(1);
        ImGui::TreePop();
    }

    if (ImGui::TreeNode("About the Algorithm"))
    {
        ImGui::TextWrapped("The Sieve of Eratosthenes marks multiples of each prime starting "
            "from p². Numbers remaining unmarked are prime. Time: O(N log log N). "
            "Space: O(N). For N=1,000,000 it runs in ~10ms.");
        ImGui::TreePop();
    }
}
