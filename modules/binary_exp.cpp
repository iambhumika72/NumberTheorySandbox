/*
 * File    : modules/binary_exp.cpp
 * Purpose : Binary Exponentiation — animated bit-indicator row, step table
 *           with slide-in rows, complexity badge, and iterative/recursive toggle.
 */

#include "imgui.h"
#include "binary_exp.h"
#include "theme.h"
#include "animator.h"
#include "utils.h"

#include <vector>
#include <string>
#include <cstring>
#include <cmath>

// ── Step record ───────────────────────────────────────────────────────────────
struct BinStep {
    int       stepNum;
    long long bRemain;
    std::string bBin;
    bool      multiply;
    long long curBase;
    long long runResult;
};

// ── Persistent state ──────────────────────────────────────────────────────────
static char s_aBuf[32] = "2";
static char s_bBuf[32] = "10";
static char s_mBuf[32] = "1000000007";
static bool s_useMod   = true;
static int  s_methodIdx = 0;  // 0=iterative, 1=recursive
static bool s_computed  = false;
static std::string s_errorMsg;
static long long s_result = 0;
static long long s_aVal = 2, s_bVal = 10, s_mVal = 1000000007LL;

static std::vector<BinStep> s_steps;

// Animation: one slide timer per row
static std::vector<SlideTimer> s_rowSlide;
static float  s_rowRevealTimer = 0.0f;
static int    s_rowsRevealed   = 0;

// Badge
static AnimatedFloat s_badgeSlide, s_badgeAlpha;
static bool s_badgeInited = false;

// ── Algorithm ─────────────────────────────────────────────────────────────────
static long long binpow(long long a, long long b, long long mod, std::vector<BinStep>& steps)
{
    long long result = 1;
    if (mod > 0) a %= mod;
    int sn = 1;
    while (b > 0)
    {
        BinStep st;
        st.stepNum   = sn++;
        st.bRemain   = b;
        std::string bin = toBinary(b, 8);
        size_t f = bin.find('1');
        st.bBin = (f != std::string::npos) ? bin.substr(f) : "0";
        st.multiply  = (b & 1) != 0;
        if (st.multiply) result = mod > 0 ? result * a % mod : result * a;
        st.curBase   = a;
        st.runResult = result;
        steps.push_back(st);
        a = mod > 0 ? a * a % mod : a * a;
        b >>= 1;
    }
    return result;
}

static long long binpow_rec(long long a, long long b, long long mod)
{
    if (b == 0) return 1;
    long long h = binpow_rec(a, b / 2, mod);
    long long r = mod > 0 ? h * h % mod : h * h;
    if (b & 1) r = mod > 0 ? r * a % mod : r * a;
    return r;
}

// ── Public ────────────────────────────────────────────────────────────────────
void BinaryExp_Reset()
{
    snprintf(s_aBuf, sizeof(s_aBuf), "2");
    snprintf(s_bBuf, sizeof(s_bBuf), "10");
    snprintf(s_mBuf, sizeof(s_mBuf), "1000000007");
    s_useMod = true; s_methodIdx = 0; s_computed = false;
    s_errorMsg.clear(); s_result = 0; s_steps.clear();
    s_rowSlide.clear(); s_rowRevealTimer = 0; s_rowsRevealed = 0;
    s_badgeInited = false;
    s_badgeSlide.SetImmediate(60.0f); s_badgeAlpha.SetImmediate(0.0f);
}

void BinaryExp_Render(float dt)
{
    if (!s_badgeInited)
    {
        s_badgeSlide.SetImmediate(60.0f); s_badgeSlide.SetTarget(0.0f);
        s_badgeAlpha.SetImmediate(0.0f);  s_badgeAlpha.SetTarget(1.0f);
        s_badgeInited = true;
    }
    s_badgeSlide.Update(8.0f, dt);
    s_badgeAlpha.Update(8.0f, dt);

    // Animate row reveals
    if (s_computed && s_rowsRevealed < (int)s_steps.size())
    {
        s_rowRevealTimer += dt;
        if (s_rowRevealTimer > 0.08f)
        {
            s_rowRevealTimer = 0.0f;
            if (s_rowsRevealed < (int)s_rowSlide.size())
                s_rowSlide[s_rowsRevealed].Start(0.25f);
            ++s_rowsRevealed;
        }
    }
    for (auto& sl : s_rowSlide) sl.Advance(dt);

    // ── Header ───────────────────────────────────────────────────────────────
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos();
    float ww  = ImGui::GetWindowWidth();
    float hdrH = 70.0f;
    dl->AddRectFilled(wp, ImVec2(wp.x+ww, wp.y+hdrH), Theme::U32A(Theme::ACCENT_BINEXP, 0.07f));
    dl->AddLine(ImVec2(wp.x, wp.y+hdrH-1), ImVec2(wp.x+ww, wp.y+hdrH-1),
        Theme::U32A(Theme::ACCENT_BINEXP, 0.50f), 2.0f);

    ImGui::SetCursorPos(ImVec2(16, 12));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::ACCENT_BINEXP);
    ImGui::SetWindowFontScale(1.30f);
    ImGui::Text("Binary Exponentiation");
    ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
    ImGui::SetCursorPos(ImVec2(16, 40));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::COLOR_TEXT_DIM);
    ImGui::TextUnformatted("Fast modular exponentiation via repeated squaring");
    ImGui::PopStyleColor();

    // Badge
    {
        const char* badge = "O(log b)";
        ImVec2 ts = ImGui::CalcTextSize(badge);
        float bw = ts.x+20, bh = 22, bx = wp.x+ww-bw-16-s_badgeSlide.Get(), by = wp.y+24;
        float ba = s_badgeAlpha.Get();
        dl->AddRectFilled(ImVec2(bx,by), ImVec2(bx+bw,by+bh), Theme::U32A(Theme::ACCENT_BINEXP,0.18f*ba), 11.0f);
        dl->AddRect(ImVec2(bx,by), ImVec2(bx+bw,by+bh), Theme::U32A(Theme::ACCENT_BINEXP,0.60f*ba), 11.0f, 0, 1.5f);
        dl->AddText(ImVec2(bx+10, by+(bh-ts.y)*0.5f), Theme::U32A(Theme::ACCENT_BINEXP, ba), badge);
    }

    ImGui::SetCursorPosY(hdrH + 12.0f);
    ImGui::SetCursorPosX(16.0f);

    // ── Inputs ───────────────────────────────────────────────────────────────
    float lw = 90.0f, fw = 130.0f;
    ImGui::Text("Base (a):"); ImGui::SameLine(lw);
    ImGui::SetNextItemWidth(fw); ImGui::InputText("##BA", s_aBuf, sizeof(s_aBuf), ImGuiInputTextFlags_CharsDecimal);

    ImGui::Text("Exponent (b):"); ImGui::SameLine(lw);
    ImGui::SetNextItemWidth(fw); ImGui::InputText("##BB", s_bBuf, sizeof(s_bBuf), ImGuiInputTextFlags_CharsDecimal);

    ImGui::Text("Modulus (m):"); ImGui::SameLine(lw);
    if (!s_useMod) ImGui::BeginDisabled();
    ImGui::SetNextItemWidth(fw); ImGui::InputText("##BM", s_mBuf, sizeof(s_mBuf), ImGuiInputTextFlags_CharsDecimal);
    if (!s_useMod) ImGui::EndDisabled();
    ImGui::SameLine(); ImGui::Checkbox("Use mod", &s_useMod);

    ImGui::Spacing();
    ImGui::Text("Method:"); ImGui::SameLine();
    ImGui::RadioButton("Iterative", &s_methodIdx, 0); ImGui::SameLine();
    ImGui::RadioButton("Recursive", &s_methodIdx, 1);

    // Validate
    bool valid = true;
    s_errorMsg.clear();
    try { s_aVal = std::stoll(s_aBuf); } catch(...) { valid=false; s_errorMsg="Invalid base."; }
    if (valid) try { s_bVal = std::stoll(s_bBuf); } catch(...) { valid=false; s_errorMsg="Invalid exponent."; }
    if (valid && s_bVal < 0) { valid=false; s_errorMsg="Exponent must be ≥ 0."; }
    if (valid && s_useMod) {
        try { s_mVal = std::stoll(s_mBuf); } catch(...) { valid=false; s_errorMsg="Invalid modulus."; }
        if (valid && s_mVal <= 1) { valid=false; s_errorMsg="Modulus must be > 1."; }
    }

    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Button,       Theme::U32(Theme::Dim(Theme::ACCENT_BINEXP,0.25f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::U32(Theme::Dim(Theme::ACCENT_BINEXP,0.40f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  Theme::U32(Theme::ACCENT_BINEXP));
    bool clicked = ImGui::Button("  Compute  ");
    ImGui::PopStyleColor(3);
    ImGui::SameLine();
    if (ImGui::Button("  Reset  ")) BinaryExp_Reset();

    if (!s_errorMsg.empty()) ImGui::TextColored(Theme::COLOR_ERROR, "%s", s_errorMsg.c_str());

    if (clicked && valid)
    {
        s_steps.clear(); s_rowsRevealed = 0; s_rowRevealTimer = 0;
        long long mod = s_useMod ? s_mVal : 0LL;
        if (s_methodIdx == 0)
            s_result = binpow(s_aVal, s_bVal, mod, s_steps);
        else
            s_result = binpow_rec(s_aVal, s_bVal, mod);
        s_rowSlide.assign(s_steps.size(), SlideTimer{});
        s_computed = true;
    }

    // ── Result ───────────────────────────────────────────────────────────────
    if (s_computed)
    {
        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::ACCENT_BINEXP);
        ImGui::SetWindowFontScale(1.20f);
        if (s_useMod)
            ImGui::Text("%lld ^ %lld  mod  %lld  =  %lld", s_aVal, s_bVal, s_mVal, s_result);
        else
            ImGui::Text("%lld ^ %lld  =  %lld", s_aVal, s_bVal, s_result);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleColor();

        // Exponent binary display
        std::string bbin = toBinary(s_bVal, 16);
        size_t f = bbin.find('1');
        if (f != std::string::npos) bbin = bbin.substr(f); else bbin = "0";
        ImGui::Text("Exponent in binary: "); ImGui::SameLine();
        ImGui::TextColored(Theme::ACCENT_BINEXP, "%s", bbin.c_str());

        // ── Bit indicator row ─────────────────────────────────────────────────
        ImGui::Spacing();
        ImGui::TextColored(Theme::COLOR_TEXT_DIM, "Bit scan (LSB→MSB: multiply when bit=1):");
        ImGui::Spacing();
        {
            ImVec2 orig = ImGui::GetCursorScreenPos();
            ImDrawList* bdl = ImGui::GetWindowDrawList();
            int nbits = (int)bbin.size();
            float bsz = 26.0f, bgap = 3.0f;
            for (int i = 0; i < nbits; ++i)
            {
                bool isOne = (bbin[nbits-1-i] == '1');
                // Which step index processes this bit?
                int stepForBit = i; // bits processed LSB first = step index
                bool processed = (stepForBit < s_rowsRevealed);
                bool current   = (stepForBit == s_rowsRevealed - 1);

                float x = orig.x + i * (bsz + bgap);
                ImVec4 bgcol = isOne
                    ? (processed ? Theme::ACCENT_BINEXP : Theme::Dim(Theme::ACCENT_BINEXP, 0.35f))
                    : (processed ? Theme::BG_CARD : Theme::Dim(Theme::BG_CARD, 0.5f));
                if (current)
                {
                    float pulse = Pulse(3.0f);
                    bgcol = LerpColor(bgcol, ImVec4(1,1,0.4f,1), pulse * 0.4f);
                }
                bdl->AddRectFilled(ImVec2(x, orig.y), ImVec2(x+bsz, orig.y+bsz), Theme::U32(bgcol), 4.0f);
                bdl->AddRect(ImVec2(x, orig.y), ImVec2(x+bsz, orig.y+bsz),
                    Theme::U32A(isOne ? Theme::ACCENT_BINEXP : Theme::COLOR_BORDER, 0.5f), 4.0f);
                char lbl[4]; snprintf(lbl, sizeof(lbl), "%c", bbin[nbits-1-i]);
                ImVec2 ts = ImGui::CalcTextSize(lbl);
                bdl->AddText(ImVec2(x+(bsz-ts.x)*0.5f, orig.y+(bsz-ts.y)*0.5f),
                    IM_COL32(230,240,255,255), lbl);
            }
            ImGui::Dummy(ImVec2((float)nbits*(bsz+bgap), bsz+6.0f));
        }

        // ── Step table ────────────────────────────────────────────────────────
        if (s_methodIdx == 0 && !s_steps.empty())
        {
            ImGui::Spacing();
            ImGui::TextColored(Theme::COLOR_TEXT_DIM, "Step-by-step trace:");
            if (ImGui::BeginTable("##BET", 5,
                    ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|
                    ImGuiTableFlags_ScrollY|ImGuiTableFlags_SizingFixedFit,
                    ImVec2(0, 150)))
            {
                ImGui::TableSetupScrollFreeze(0,1);
                ImGui::TableSetupColumn("Step",      ImGuiTableColumnFlags_WidthFixed, 45);
                ImGui::TableSetupColumn("b remain",  ImGuiTableColumnFlags_WidthFixed, 80);
                ImGui::TableSetupColumn("b binary",  ImGuiTableColumnFlags_WidthFixed, 90);
                ImGui::TableSetupColumn("Multiply?", ImGuiTableColumnFlags_WidthFixed, 80);
                ImGui::TableSetupColumn("Result",    ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();

                for (int i = 0; i < (int)s_steps.size() && i < s_rowsRevealed; ++i)
                {
                    float prog = (i < (int)s_rowSlide.size()) ? s_rowSlide[i].Get() : 1.0f;
                    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, prog);
                    const BinStep& st = s_steps[i];
                    ImGui::TableNextRow();
                    if (st.multiply)
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,
                            Theme::U32A(Theme::ACCENT_BINEXP, 0.12f));
                    ImGui::TableSetColumnIndex(0); ImGui::Text("%d", st.stepNum);
                    ImGui::TableSetColumnIndex(1); ImGui::Text("%lld", st.bRemain);
                    ImGui::TableSetColumnIndex(2); ImGui::Text("%s", st.bBin.c_str());
                    ImGui::TableSetColumnIndex(3);
                    if (st.multiply)
                        ImGui::TextColored(Theme::COLOR_SUCCESS, "YES (bit=1)");
                    else
                        ImGui::TextDisabled("no (bit=0)");
                    ImGui::TableSetColumnIndex(4); ImGui::Text("%lld", st.runResult);
                    ImGui::PopStyleVar();
                }
                ImGui::EndTable();
            }
        }
        else if (s_methodIdx == 1)
        {
            ImGui::Spacing();
            ImGui::TextWrapped("Recursive: binpow(%lld, %lld, %lld) = %lld  "
                "(switch to Iterative mode for step trace)", s_aVal, s_bVal, s_useMod ? s_mVal : 0LL, s_result);
        }

        // ── Complexity comparison ─────────────────────────────────────────────
        ImGui::Spacing();
        if (ImGui::TreeNode("Complexity Analysis"))
        {
            long long b = s_bVal > 0 ? s_bVal : 1;
            double logb = log2((double)b > 1 ? (double)b : 2);
            ImGui::Columns(3, "bcplx", true);
            ImGui::TextColored(Theme::ACCENT_BINEXP, "Binary Exp"); ImGui::Text("O(log b)");
            ImGui::Text("~%.0f ops", logb);
            ImGui::NextColumn();
            ImGui::TextColored(Theme::COLOR_ERROR, "Brute Force"); ImGui::Text("O(b)");
            ImGui::Text("%lld ops", b);
            ImGui::NextColumn();
            ImGui::TextColored(Theme::COLOR_SUCCESS, "Speedup");
            ImGui::Text("%.0fx faster", (double)b / logb);
            ImGui::Columns(1);
            ImGui::TreePop();
        }
    }
}
