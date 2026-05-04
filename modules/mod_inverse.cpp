/*
 * File    : modules/mod_inverse.cpp
 * Purpose : Modular Inverse — Extended Euclidean (staircase animation) +
 *           Fermat's Little Theorem (binpow trace). Tab-based UI, verification flash.
 */

#include "imgui.h"
#include "mod_inverse.h"
#include "theme.h"
#include "animator.h"
#include "utils.h"

#include <vector>
#include <string>
#include <cstring>

// ── GCD step record ───────────────────────────────────────────────────────────
struct GcdStep { long long a, b, q, r; };

// Fermat step record
struct FStep { int step; long long bRemain; std::string bBin; bool mult; long long res; };

// ── Persistent state ──────────────────────────────────────────────────────────
static char s_aBuf[32] = "7";
static char s_mBuf[32] = "13";
static int  s_method   = 0;   // 0 = Extended GCD, 1 = Fermat

static bool s_computed  = false;
static bool s_hasResult = false;
static long long s_result = 0, s_aVal = 7, s_mVal = 13, s_gcdVal = 1;
static std::string s_errorMsg, s_warnMsg;

// Extended GCD
static std::vector<GcdStep> s_gcdSteps;
static long long s_bezX = 0;
static std::vector<SlideTimer> s_stepSlide;
static float s_stepRevealTimer = 0;
static int   s_stepsRevealed   = 0;

// Fermat
static std::vector<FStep> s_fermatSteps;
static std::vector<SlideTimer> s_fSlide;
static float s_fRevealTimer = 0;
static int   s_fRevealed    = 0;

// Verify flash
static float s_verifyFlash = 0.0f;

// Badge
static AnimatedFloat s_badgeSlide, s_badgeAlpha;
static bool s_badgeInited = false;

// ── Extended GCD with step recording ─────────────────────────────────────────
static long long extGcdSteps(long long a, long long b, long long& x, long long& y,
    std::vector<GcdStep>& steps)
{
    if (b == 0) { x = 1; y = 0; return a; }
    GcdStep st; st.a=a; st.b=b; st.q=a/b; st.r=a%b;
    steps.push_back(st);
    long long x1, y1;
    long long g = extGcdSteps(b, a%b, x1, y1, steps);
    x = y1; y = x1 - (a/b)*y1;
    return g;
}

// Fermat binpow with step recording
static long long fermatBinpow(long long a, long long b, long long mod, std::vector<FStep>& fs)
{
    long long result = 1; a %= mod; int sn = 1;
    while (b > 0)
    {
        FStep st; st.step=sn++; st.bRemain=b;
        std::string bin=toBinary(b,8);
        size_t f=bin.find('1'); st.bBin=(f!=std::string::npos)?bin.substr(f):"0";
        st.mult=(b&1)!=0;
        if (st.mult) result=result*a%mod;
        st.res=result; fs.push_back(st);
        a=a*a%mod; b>>=1;
    }
    return result;
}

// ── Public ────────────────────────────────────────────────────────────────────
void ModInverse_Reset()
{
    snprintf(s_aBuf,sizeof(s_aBuf),"7"); snprintf(s_mBuf,sizeof(s_mBuf),"13");
    s_method=0; s_computed=false; s_hasResult=false; s_result=0;
    s_errorMsg.clear(); s_warnMsg.clear();
    s_gcdSteps.clear(); s_stepSlide.clear(); s_stepsRevealed=0; s_stepRevealTimer=0;
    s_fermatSteps.clear(); s_fSlide.clear(); s_fRevealed=0; s_fRevealTimer=0;
    s_verifyFlash=0;
    s_badgeInited=false; s_badgeSlide.SetImmediate(60.0f); s_badgeAlpha.SetImmediate(0.0f);
}

void ModInverse_Render(float dt)
{
    if (!s_badgeInited)
    {
        s_badgeSlide.SetImmediate(60.0f); s_badgeSlide.SetTarget(0.0f);
        s_badgeAlpha.SetImmediate(0.0f);  s_badgeAlpha.SetTarget(1.0f);
        s_badgeInited=true;
    }
    s_badgeSlide.Update(8.0f,dt); s_badgeAlpha.Update(8.0f,dt);

    // Animate GCD step reveal
    if (s_computed && s_method==0 && s_stepsRevealed<(int)s_gcdSteps.size())
    {
        s_stepRevealTimer+=dt;
        if (s_stepRevealTimer>0.12f)
        {
            s_stepRevealTimer=0;
            if (s_stepsRevealed<(int)s_stepSlide.size()) s_stepSlide[s_stepsRevealed].Start(0.25f);
            ++s_stepsRevealed;
        }
    }
    for (auto& sl : s_stepSlide) sl.Advance(dt);

    // Animate Fermat step reveal
    if (s_computed && s_method==1 && s_fRevealed<(int)s_fermatSteps.size())
    {
        s_fRevealTimer+=dt;
        if (s_fRevealTimer>0.10f)
        {
            s_fRevealTimer=0;
            if (s_fRevealed<(int)s_fSlide.size()) s_fSlide[s_fRevealed].Start(0.20f);
            ++s_fRevealed;
        }
    }
    for (auto& sl : s_fSlide) sl.Advance(dt);

    if (s_verifyFlash>0) s_verifyFlash-=dt;

    // ── Header ───────────────────────────────────────────────────────────────
    ImDrawList* dl=ImGui::GetWindowDrawList();
    ImVec2 wp=ImGui::GetWindowPos(); float ww=ImGui::GetWindowWidth(), hdrH=70.0f;
    dl->AddRectFilled(wp,ImVec2(wp.x+ww,wp.y+hdrH),Theme::U32A(Theme::ACCENT_MODINV,0.07f));
    dl->AddLine(ImVec2(wp.x,wp.y+hdrH-1),ImVec2(wp.x+ww,wp.y+hdrH-1),Theme::U32A(Theme::ACCENT_MODINV,0.50f),2.0f);

    ImGui::SetCursorPos(ImVec2(16,12));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::ACCENT_MODINV);
    ImGui::SetWindowFontScale(1.30f); ImGui::Text("Modular Inverse"); ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
    ImGui::SetCursorPos(ImVec2(16,40));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::COLOR_TEXT_DIM);
    ImGui::TextUnformatted("Find a^(-1) mod m  such that  (a × a^-1) ≡ 1 (mod m)");
    ImGui::PopStyleColor();

    {
        const char* badge = s_method==0 ? "O(log min(a,m))" : "O(log m)";
        ImVec2 ts=ImGui::CalcTextSize(badge);
        float bw=ts.x+20,bh=22,bx=wp.x+ww-bw-16-s_badgeSlide.Get(),by=wp.y+24,ba=s_badgeAlpha.Get();
        dl->AddRectFilled(ImVec2(bx,by),ImVec2(bx+bw,by+bh),Theme::U32A(Theme::ACCENT_MODINV,0.18f*ba),11.0f);
        dl->AddRect(ImVec2(bx,by),ImVec2(bx+bw,by+bh),Theme::U32A(Theme::ACCENT_MODINV,0.60f*ba),11.0f,0,1.5f);
        dl->AddText(ImVec2(bx+10,by+(bh-ts.y)*0.5f),Theme::U32A(Theme::ACCENT_MODINV,ba),badge);
    }

    ImGui::SetCursorPosY(hdrH+12.0f); ImGui::SetCursorPosX(16.0f);

    // ── Inputs ───────────────────────────────────────────────────────────────
    float lw=110.0f;
    ImGui::Text("Number (a):"); ImGui::SameLine(lw);
    ImGui::SetNextItemWidth(130.0f); ImGui::InputText("##MIA",s_aBuf,sizeof(s_aBuf),ImGuiInputTextFlags_CharsDecimal);
    ImGui::Text("Modulus (m):"); ImGui::SameLine(lw);
    ImGui::SetNextItemWidth(130.0f); ImGui::InputText("##MIM",s_mBuf,sizeof(s_mBuf),ImGuiInputTextFlags_CharsDecimal);
    ImGui::Spacing();

    // Method tabs
    ImGui::PushStyleColor(ImGuiCol_Tab,       Theme::BG_CARD);
    ImGui::PushStyleColor(ImGuiCol_TabActive,  Theme::WithAlpha(Theme::ACCENT_MODINV,0.55f));
    ImGui::PushStyleColor(ImGuiCol_TabHovered, Theme::WithAlpha(Theme::ACCENT_MODINV,0.30f));
    if (ImGui::BeginTabBar("##MITabs"))
    {
        if (ImGui::BeginTabItem("Extended GCD")) { s_method=0; ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("Fermat's Theorem")) { s_method=1; ImGui::EndTabItem(); }
        ImGui::EndTabBar();
    }
    ImGui::PopStyleColor(3);

    // Validate
    bool valid=true; s_errorMsg.clear(); s_warnMsg.clear();
    try{s_aVal=std::stoll(s_aBuf);}catch(...){valid=false;s_errorMsg="Invalid number a.";}
    if(valid)try{s_mVal=std::stoll(s_mBuf);}catch(...){valid=false;s_errorMsg="Invalid modulus m.";}
    if(valid&&s_mVal<=1){valid=false;s_errorMsg="Modulus must be > 1.";}
    if(valid&&s_aVal<=0){valid=false;s_errorMsg="Number a must be > 0.";}
    if(valid&&s_method==1&&!isPrime(s_mVal)) s_warnMsg="Warning: m is not prime. Fermat's method requires prime m.";

    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Button,       Theme::U32(Theme::Dim(Theme::ACCENT_MODINV,0.25f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::U32(Theme::Dim(Theme::ACCENT_MODINV,0.40f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  Theme::U32(Theme::ACCENT_MODINV));
    bool go=ImGui::Button("  Compute Inverse  ");
    ImGui::PopStyleColor(3);
    ImGui::SameLine();
    if(ImGui::Button("  Reset  ")) ModInverse_Reset();

    if(!s_errorMsg.empty()) ImGui::TextColored(Theme::COLOR_ERROR,"%s",s_errorMsg.c_str());
    if(!s_warnMsg.empty())  ImGui::TextColored(Theme::COLOR_WARN,"%s",s_warnMsg.c_str());

    if(go && valid)
    {
        s_gcdSteps.clear(); s_fermatSteps.clear();
        s_stepsRevealed=0; s_stepRevealTimer=0;
        s_fRevealed=0; s_fRevealTimer=0;
        s_computed=true; s_hasResult=false;

        if(s_method==0)
        {
            long long x,y;
            s_gcdVal=extGcdSteps(s_aVal,s_mVal,x,y,s_gcdSteps);
            s_stepSlide.assign(s_gcdSteps.size(),SlideTimer{});
            if(s_gcdVal!=1) s_errorMsg="Inverse does not exist: gcd(a,m)="+std::to_string(s_gcdVal)+" ≠ 1";
            else { s_bezX=x; s_result=((x%s_mVal)+s_mVal)%s_mVal; s_hasResult=true; s_verifyFlash=0.5f; }
        }
        else
        {
            s_gcdVal=gcd(s_aVal,s_mVal);
            if(s_gcdVal!=1) s_errorMsg="Inverse does not exist: gcd(a,m)="+std::to_string(s_gcdVal)+" ≠ 1";
            else { s_result=fermatBinpow(s_aVal,s_mVal-2,s_mVal,s_fermatSteps); s_hasResult=true; s_verifyFlash=0.5f; s_fSlide.assign(s_fermatSteps.size(),SlideTimer{}); }
        }
    }

    // ── Result ───────────────────────────────────────────────────────────────
    if(s_computed && s_hasResult)
    {
        ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();
        ImGui::PushStyleColor(ImGuiCol_Text, Theme::ACCENT_MODINV);
        ImGui::SetWindowFontScale(1.20f);
        ImGui::Text("%lld^(-1) mod %lld  =  %lld", s_aVal, s_mVal, s_result);
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleColor();

        long long verify=(s_aVal%s_mVal)*(s_result%s_mVal)%s_mVal;
        float flash=s_verifyFlash>0?FlashIntensity(s_verifyFlash,0.5f):0;
        ImVec4 vc=LerpColor(Theme::COLOR_SUCCESS,ImVec4(1,1,1,1),flash*0.5f);
        if(verify==1)
            ImGui::TextColored(vc,"Verification: (%lld × %lld) mod %lld = %lld  ✓",s_aVal,s_result,s_mVal,verify);
        else
            ImGui::TextColored(Theme::COLOR_ERROR,"Verification FAILED!");

        ImGui::Spacing();

        // ── Extended GCD staircase ────────────────────────────────────────────
        if(s_method==0 && !s_gcdSteps.empty())
        {
            ImGui::TextColored(Theme::COLOR_TEXT_DIM,"Extended Euclidean Algorithm — division steps:");
            ImGui::BeginChild("##GcdStairs", ImVec2(0,150), true);
            ImDrawList* sdl=ImGui::GetWindowDrawList();
            float xBase=ImGui::GetCursorScreenPos().x+8;
            float yBase=ImGui::GetCursorScreenPos().y+4;
            float indent=0, rowH=26.0f;
            for(int i=0;i<(int)s_gcdSteps.size()&&i<s_stepsRevealed;++i)
            {
                float alpha=(i<(int)s_stepSlide.size())?s_stepSlide[i].Get():1.0f;
                float slideOff=(1.0f-alpha)*-30.0f;
                const GcdStep& g=s_gcdSteps[i];
                char buf[128]; snprintf(buf,sizeof(buf),"%lld  =  %lld × %lld  +  %lld",g.a,g.q,g.b,g.r);
                float ty=yBase+i*rowH;
                sdl->AddText(ImVec2(xBase+indent+slideOff,ty),Theme::U32A(Theme::COLOR_TEXT_MAIN,alpha),buf);
                // Arrow down
                if(i<(int)s_gcdSteps.size()-1)
                {
                    float arrowX=xBase+indent+slideOff+4;
                    sdl->AddLine(ImVec2(arrowX,ty+18),ImVec2(arrowX,ty+rowH),
                        Theme::U32A(Theme::ACCENT_MODINV,0.4f*alpha),1.5f);
                }
                indent+=12.0f;
            }
            ImGui::Dummy(ImVec2(400,(float)s_gcdSteps.size()*rowH+10));
            ImGui::EndChild();

            ImGui::Spacing();
            ImGui::TextWrapped("Back-substitution:  x = %lld  →  inverse = ((%lld %% %lld) + %lld) %% %lld = %lld",
                s_bezX, s_bezX, s_mVal, s_mVal, s_mVal, s_result);
        }
        // ── Fermat step table ─────────────────────────────────────────────────
        else if(s_method==1 && !s_fermatSteps.empty())
        {
            ImGui::Text("Fermat: a^(m-2) mod m  =  %lld^%lld mod %lld", s_aVal, s_mVal-2, s_mVal);
            if(ImGui::BeginTable("##FT",4,ImGuiTableFlags_Borders|ImGuiTableFlags_RowBg|ImGuiTableFlags_ScrollY|ImGuiTableFlags_SizingFixedFit,ImVec2(0,130)))
            {
                ImGui::TableSetupScrollFreeze(0,1);
                ImGui::TableSetupColumn("Step",     ImGuiTableColumnFlags_WidthFixed,45);
                ImGui::TableSetupColumn("b binary", ImGuiTableColumnFlags_WidthFixed,80);
                ImGui::TableSetupColumn("Multiply?",ImGuiTableColumnFlags_WidthFixed,80);
                ImGui::TableSetupColumn("Result",   ImGuiTableColumnFlags_WidthStretch);
                ImGui::TableHeadersRow();
                for(int i=0;i<(int)s_fermatSteps.size()&&i<s_fRevealed;++i)
                {
                    float alpha=(i<(int)s_fSlide.size())?s_fSlide[i].Get():1.0f;
                    ImGui::PushStyleVar(ImGuiStyleVar_Alpha,alpha);
                    const FStep& fs=s_fermatSteps[i];
                    ImGui::TableNextRow();
                    if(fs.mult) ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0,Theme::U32A(Theme::ACCENT_MODINV,0.12f));
                    ImGui::TableSetColumnIndex(0); ImGui::Text("%d",fs.step);
                    ImGui::TableSetColumnIndex(1); ImGui::Text("%s",fs.bBin.c_str());
                    ImGui::TableSetColumnIndex(2);
                    if(fs.mult) ImGui::TextColored(Theme::COLOR_SUCCESS,"YES");
                    else ImGui::TextDisabled("no");
                    ImGui::TableSetColumnIndex(3); ImGui::Text("%lld",fs.res);
                    ImGui::PopStyleVar();
                }
                ImGui::EndTable();
            }
        }
    }

    ImGui::Spacing(); ImGui::Separator();
    if(ImGui::TreeNode("About modular inverse"))
    {
        ImGui::TextWrapped("The modular inverse of a mod m is x where (a*x)≡1(mod m). "
            "Exists iff gcd(a,m)=1.\n"
            "Extended GCD: O(log min(a,m)) — works for any modulus.\n"
            "Fermat's: a^(m-2) mod m — only when m is prime, O(log m).");
        ImGui::TreePop();
    }
}
