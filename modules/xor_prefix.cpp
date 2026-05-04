/*
 * File    : modules/xor_prefix.cpp
 * Purpose : XOR Prefix Array — animated build sequence, query highlight,
 *           query history table with slide-in rows, complexity badge.
 */

#include "imgui.h"
#include "xor_prefix.h"
#include "theme.h"
#include "animator.h"
#include "utils.h"

#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>
#include <ctime>

struct XorQuery { int L, R, result, prefR, prefL; };

// ── Persistent state ──────────────────────────────────────────────────────────
static char s_arrBuf[256] = "3 1 4 1 5 9 2 6 5 3";
static char s_LBuf[16]    = "2";
static char s_RBuf[16]    = "6";

static std::vector<int> s_arr;
static std::vector<int> s_pfx;   // s_pfx[0]=0, s_pfx[i] = XOR of arr[0..i-1]
static bool s_built   = false;
static bool s_queried = false;
static int  s_qL = -1, s_qR = -1, s_qResult = 0;
static std::vector<XorQuery> s_history;
static std::string s_errorMsg;

// Build animation: reveal prefix boxes one by one
static int   s_buildReveal  = 0;
static float s_buildTimer   = 0.0f;
static bool  s_building     = false;

// Per-cell slide-in for prefix boxes
static std::vector<SlideTimer> s_pfxSlide;

// Query animation
static float s_queryFlash  = 0.0f;  // countdown timer for result flash

// Badge
static AnimatedFloat s_badgeSlide, s_badgeAlpha;
static bool s_badgeInited = false;

// ── Helpers ───────────────────────────────────────────────────────────────────
static void DrawArrayBoxes(ImDrawList* dl, ImVec2 origin,
    const std::vector<int>& arr, bool showIndex,
    int hlL, int hlR,       // range highlight
    int spA, int spB,       // single special marks
    float cellAlpha = 1.0f, int maxCount = -1)
{
    const float SZ = 42.0f, GAP = 5.0f, STEP = SZ + GAP;
    int n = (maxCount >= 0 && maxCount < (int)arr.size()) ? maxCount : (int)arr.size();

    for (int i = 0; i < n; ++i)
    {
        float x = origin.x + i * STEP;
        float y = origin.y + (showIndex ? 18.0f : 0.0f);

        ImVec4 bg = Theme::BG_CARD;
        if (i >= hlL && i <= hlR && hlL >= 0)
            bg = Theme::WithAlpha(Theme::ACCENT_XOR, 0.35f);
        if (i == spA || i == spB)
            bg = Theme::WithAlpha(Theme::ACCENT_XOR, 0.60f);

        ImU32 bgU = Theme::U32A(bg, cellAlpha);
        dl->AddRectFilled(ImVec2(x,y), ImVec2(x+SZ,y+SZ), bgU, 5.0f);
        dl->AddRect(ImVec2(x,y), ImVec2(x+SZ,y+SZ),
            Theme::U32A(Theme::COLOR_BORDER, 0.6f * cellAlpha), 5.0f);

        if (showIndex)
        {
            char idx[8]; snprintf(idx, sizeof(idx), "[%d]", i);
            ImVec2 ts = ImGui::CalcTextSize(idx);
            dl->AddText(ImVec2(x+(SZ-ts.x)*0.5f, origin.y+(18-ts.y)*0.5f),
                Theme::U32A(Theme::COLOR_TEXT_DIM, cellAlpha), idx);
        }

        char val[16]; snprintf(val, sizeof(val), "%d", arr[i]);
        ImVec2 ts = ImGui::CalcTextSize(val);
        ImVec4 tc = (i >= hlL && i <= hlR && hlL >= 0) || i == spA || i == spB
            ? Theme::COLOR_TEXT_MAIN : Theme::COLOR_TEXT_DIM;
        dl->AddText(ImVec2(x+(SZ-ts.x)*0.5f, y+(SZ-ts.y)*0.5f),
            Theme::U32A(tc, cellAlpha), val);
    }
}

// ── Public ────────────────────────────────────────────────────────────────────
void XorPrefix_Reset()
{
    snprintf(s_arrBuf, sizeof(s_arrBuf), "3 1 4 1 5 9 2 6 5 3");
    snprintf(s_LBuf, sizeof(s_LBuf), "2");
    snprintf(s_RBuf, sizeof(s_RBuf), "6");
    s_arr.clear(); s_pfx.clear();
    s_built = false; s_queried = false; s_qL = s_qR = -1;
    s_history.clear(); s_errorMsg.clear();
    s_buildReveal = 0; s_buildTimer = 0; s_building = false;
    s_pfxSlide.clear(); s_queryFlash = 0;
    s_badgeInited = false;
    s_badgeSlide.SetImmediate(60.0f); s_badgeAlpha.SetImmediate(0.0f);
}

void XorPrefix_Render(float dt)
{
    if (!s_badgeInited)
    {
        s_badgeSlide.SetImmediate(60.0f); s_badgeSlide.SetTarget(0.0f);
        s_badgeAlpha.SetImmediate(0.0f);  s_badgeAlpha.SetTarget(1.0f);
        s_badgeInited = true;
    }
    s_badgeSlide.Update(8.0f, dt);
    s_badgeAlpha.Update(8.0f, dt);

    // Build animation
    if (s_building && s_buildReveal < (int)s_pfx.size())
    {
        s_buildTimer += dt;
        if (s_buildTimer >= 0.10f)
        {
            s_buildTimer = 0.0f;
            if (s_buildReveal < (int)s_pfxSlide.size())
                s_pfxSlide[s_buildReveal].Start(0.20f);
            ++s_buildReveal;
            if (s_buildReveal >= (int)s_pfx.size())
            { s_building = false; s_built = true; }
        }
    }
    for (auto& sl : s_pfxSlide) sl.Advance(dt);

    if (s_queryFlash > 0) s_queryFlash -= dt;

    // ── Header ───────────────────────────────────────────────────────────────
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos();
    float ww = ImGui::GetWindowWidth(), hdrH = 70.0f;
    dl->AddRectFilled(wp, ImVec2(wp.x+ww, wp.y+hdrH), Theme::U32A(Theme::ACCENT_XOR, 0.07f));
    dl->AddLine(ImVec2(wp.x, wp.y+hdrH-1), ImVec2(wp.x+ww, wp.y+hdrH-1),
        Theme::U32A(Theme::ACCENT_XOR, 0.50f), 2.0f);

    ImGui::SetCursorPos(ImVec2(16,12));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::ACCENT_XOR);
    ImGui::SetWindowFontScale(1.30f); ImGui::Text("XOR Prefix Array"); ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
    ImGui::SetCursorPos(ImVec2(16,40));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::COLOR_TEXT_DIM);
    ImGui::TextUnformatted("Build O(N) once, answer any range XOR query in O(1)");
    ImGui::PopStyleColor();

    {
        const char* badge = "Build O(N)  |  Query O(1)";
        ImVec2 ts = ImGui::CalcTextSize(badge);
        float bw=ts.x+20,bh=22,bx=wp.x+ww-bw-16-s_badgeSlide.Get(),by=wp.y+24,ba=s_badgeAlpha.Get();
        dl->AddRectFilled(ImVec2(bx,by),ImVec2(bx+bw,by+bh),Theme::U32A(Theme::ACCENT_XOR,0.18f*ba),11.0f);
        dl->AddRect(ImVec2(bx,by),ImVec2(bx+bw,by+bh),Theme::U32A(Theme::ACCENT_XOR,0.60f*ba),11.0f,0,1.5f);
        dl->AddText(ImVec2(bx+10,by+(bh-ts.y)*0.5f),Theme::U32A(Theme::ACCENT_XOR,ba),badge);
    }

    ImGui::SetCursorPosY(hdrH + 12.0f); ImGui::SetCursorPosX(16.0f);

    // ── Array input ───────────────────────────────────────────────────────────
    ImGui::Text("Array (space-separated, max 20):");
    ImGui::SetNextItemWidth(380.0f);
    if (ImGui::InputText("##XArr", s_arrBuf, sizeof(s_arrBuf)))
    { s_built = false; s_queried = false; s_building = false; }
    ImGui::SameLine();
    if (ImGui::Button("Random"))
    {
        srand((unsigned)time(nullptr));
        char buf[256]=""; int pos=0;
        for (int i=0;i<10;++i) { int v=rand()%32; pos+=snprintf(buf+pos,sizeof(buf)-pos,i?" %d":"%d",v); }
        snprintf(s_arrBuf, sizeof(s_arrBuf), "%s", buf);
        s_built=false; s_queried=false; s_building=false;
    }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button,       Theme::U32(Theme::Dim(Theme::ACCENT_XOR,0.25f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::U32(Theme::Dim(Theme::ACCENT_XOR,0.40f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  Theme::U32(Theme::ACCENT_XOR));
    if (ImGui::Button("Build Prefix"))
    {
        s_errorMsg.clear();
        s_arr = parseArray(std::string(s_arrBuf));
        if (s_arr.size() > 20) s_arr.resize(20);
        if (s_arr.empty()) { s_errorMsg = "Enter at least one integer."; }
        else
        {
            int n=(int)s_arr.size();
            s_pfx.resize(n+1); s_pfx[0]=0;
            for (int i=0;i<n;++i) s_pfx[i+1]=s_pfx[i]^s_arr[i];
            s_pfxSlide.assign(n+1, SlideTimer{});
            s_buildReveal=0; s_buildTimer=0; s_building=true;
            s_built=false; s_queried=false; s_history.clear();
        }
    }
    ImGui::PopStyleColor(3);
    if (!s_errorMsg.empty()) ImGui::TextColored(Theme::COLOR_ERROR, "%s", s_errorMsg.c_str());

    // ── Visualization ─────────────────────────────────────────────────────────
    if (!s_arr.empty())
    {
        ImGui::Spacing();
        ImGui::BeginChild("##XVis", ImVec2(0, 180), false, ImGuiWindowFlags_HorizontalScrollbar);
        ImDrawList* vdl = ImGui::GetWindowDrawList();
        ImVec2 orig = ImGui::GetCursorScreenPos();
        const float SZ=42.0f, GAP=5.0f, STEP=SZ+GAP;

        // Original array
        vdl->AddText(orig, Theme::U32(Theme::COLOR_TEXT_DIM), "Original:");
        orig.y += 16.0f;
        DrawArrayBoxes(vdl, orig, s_arr, true,
            s_queried ? s_qL : -1, s_queried ? s_qR : -1, -1, -1);
        ImGui::Dummy(ImVec2((float)s_arr.size()*STEP+10, SZ+22.0f));

        // Prefix array
        ImVec2 porig = ImGui::GetCursorScreenPos();
        vdl->AddText(porig, Theme::U32(Theme::COLOR_TEXT_DIM), "Prefix XOR:");
        porig.y += 16.0f;
        int shown = s_buildReveal < (int)s_pfx.size() ? s_buildReveal : (int)s_pfx.size();
        int spL = s_queried ? s_qL   : -1;
        int spR = s_queried ? s_qR+1 : -1;
        for (int i = 0; i < shown; ++i)
        {
            float alpha = (i < (int)s_pfxSlide.size()) ? s_pfxSlide[i].Get() : 1.0f;
            std::vector<int> one = {s_pfx[i]};
            DrawArrayBoxes(vdl, ImVec2(porig.x + i*(SZ+GAP), porig.y),
                one, false, -1, -1, (i==spL)?0:-1, (i==spR)?0:-1, alpha);
        }
        ImGui::Dummy(ImVec2((float)(s_pfx.size())*STEP+10, SZ+6.0f));
        ImGui::EndChild();
    }

    // ── Query ─────────────────────────────────────────────────────────────────
    if (s_built)
    {
        ImGui::Spacing();
        ImGui::Text("Query (0-indexed):  L ="); ImGui::SameLine();
        ImGui::SetNextItemWidth(55.0f); ImGui::InputText("##XL", s_LBuf, sizeof(s_LBuf), ImGuiInputTextFlags_CharsDecimal);
        ImGui::SameLine(); ImGui::Text("R ="); ImGui::SameLine();
        ImGui::SetNextItemWidth(55.0f); ImGui::InputText("##XR", s_RBuf, sizeof(s_RBuf), ImGuiInputTextFlags_CharsDecimal);
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button,       Theme::U32(Theme::Dim(Theme::ACCENT_XOR,0.25f)));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::U32(Theme::Dim(Theme::ACCENT_XOR,0.40f)));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  Theme::U32(Theme::ACCENT_XOR));
        if (ImGui::Button("Run Query"))
        {
            s_errorMsg.clear();
            int L=-1,R=-1; bool ok=true;
            try{L=std::stoi(s_LBuf);}catch(...){ok=false;}
            try{R=std::stoi(s_RBuf);}catch(...){ok=false;}
            int n=(int)s_arr.size();
            if (!ok||L<0||R>=n||L>R) { s_errorMsg="Invalid range: 0 ≤ L ≤ R < N"; }
            else
            {
                s_qL=L; s_qR=R;
                s_qResult = s_pfx[R+1] ^ s_pfx[L];
                s_queried = true; s_queryFlash = 0.5f;
                XorQuery q; q.L=L; q.R=R; q.result=s_qResult;
                q.prefR=s_pfx[R+1]; q.prefL=s_pfx[L];
                s_history.push_back(q);
            }
        }
        ImGui::PopStyleColor(3);
        ImGui::SameLine();
        if (ImGui::Button("Reset##XR")) XorPrefix_Reset();

        if (!s_errorMsg.empty()) ImGui::TextColored(Theme::COLOR_ERROR, "%s", s_errorMsg.c_str());

        if (s_queried)
        {
            ImGui::Spacing();
            float flash = s_queryFlash > 0 ? FlashIntensity(s_queryFlash, 0.5f) : 0.0f;
            ImVec4 resultCol = LerpColor(Theme::ACCENT_XOR, ImVec4(1,1,1,1), flash * 0.4f);
            ImGui::PushStyleColor(ImGuiCol_Text, resultCol);
            ImGui::SetWindowFontScale(1.15f);
            ImGui::Text("XOR(%d, %d)  =  prefix[%d] XOR prefix[%d]  =  %d XOR %d  =  %d",
                s_qL, s_qR, s_qR+1, s_qL, s_pfx[s_qR+1], s_pfx[s_qL], s_qResult);
            ImGui::SetWindowFontScale(1.0f);
            ImGui::PopStyleColor();
        }

        // History table
        if (!s_history.empty())
        {
            ImGui::Spacing();
            ImGui::TextColored(Theme::COLOR_TEXT_DIM, "Query History:");
            if (ImGui::BeginTable("##XHist", 5,
                    ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|
                    ImGuiTableFlags_ScrollY|ImGuiTableFlags_SizingFixedFit, ImVec2(0,90)))
            {
                ImGui::TableSetupScrollFreeze(0,1);
                ImGui::TableSetupColumn("L",         ImGuiTableColumnFlags_WidthFixed,50);
                ImGui::TableSetupColumn("R",         ImGuiTableColumnFlags_WidthFixed,50);
                ImGui::TableSetupColumn("prefix[R+1]",ImGuiTableColumnFlags_WidthFixed,90);
                ImGui::TableSetupColumn("prefix[L]", ImGuiTableColumnFlags_WidthFixed,80);
                ImGui::TableSetupColumn("Result",    ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();
                for (int i=(int)s_history.size()-1;i>=0;--i)
                {
                    const XorQuery& q=s_history[i];
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0); ImGui::Text("%d",q.L);
                    ImGui::TableSetColumnIndex(1); ImGui::Text("%d",q.R);
                    ImGui::TableSetColumnIndex(2); ImGui::Text("%d",q.prefR);
                    ImGui::TableSetColumnIndex(3); ImGui::Text("%d",q.prefL);
                    ImGui::TableSetColumnIndex(4); ImGui::TextColored(Theme::ACCENT_XOR,"%d",q.result);
                }
                ImGui::EndTable();
            }
            if (ImGui::SmallButton("Clear History")) s_history.clear();
        }
    }

    ImGui::Spacing(); ImGui::Separator();
    if (ImGui::TreeNode("About this algorithm"))
    {
        ImGui::TextWrapped("prefix[0]=0, prefix[i]=prefix[i-1] XOR arr[i-1]. "
            "Then XOR(L,R)=prefix[R+1] XOR prefix[L]. "
            "XOR is its own inverse: a XOR a = 0. Build: O(N). Query: O(1). "
            "Space: O(N).");
        ImGui::TreePop();
    }
}
