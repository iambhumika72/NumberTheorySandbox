/*
 * File    : modules/bit_playground.cpp
 * Purpose : Bit Manipulation Playground — interactive 32-bit display with
 *           clickable animated bit cells, live operation results, bit tricks.
 */

#include "imgui.h"
#include "bit_playground.h"
#include "theme.h"
#include "animator.h"
#include "utils.h"

#include <cstring>
#include <cstdint>
#include <cstdio>
#include <string>

// ── Per-bit animation ─────────────────────────────────────────────────────────
struct BitCell { AnimatedColor bg; AnimatedFloat scale; float flipTimer=0; };

static BitCell s_bitsA[32], s_bitsB[32], s_bitsRes[32];

// ── Persistent state ──────────────────────────────────────────────────────────
static char s_aBuf[24]="42", s_bBuf[24]="27";
static long long s_A=42, s_B=27;
static int  s_opIdx=0;     // 0=AND 1=OR 2=XOR 3=NOTA 4=SHL 5=SHR
static int  s_shift=1;

// Bit tricks state
static char s_trickBuf[24]="16";
static long long s_trickN=16;
static float s_trickFlash=0;
static bool  s_trickRun=false;
static bool  s_trickIsPow2=false;

// Badge
static AnimatedFloat s_badgeSlide, s_badgeAlpha;
static bool s_badgeInited=false;

static const char* s_opNames[6]={"AND","OR","XOR","NOT A","A << n","A >> n"};

// ── Bit cell helpers ──────────────────────────────────────────────────────────
static void InitBitCells(BitCell* cells, long long val, ImVec4 onCol, ImVec4 offCol)
{
    uint32_t u=(uint32_t)(val&0xFFFFFFFF);
    for(int i=0;i<32;++i)
    {
        bool b=(u>>(31-i))&1;
        cells[i].bg.SetImmediate(b?onCol:offCol);
        cells[i].scale.SetImmediate(1.0f); cells[i].scale.SetTarget(1.0f);
        cells[i].flipTimer=0;
    }
}

static void SetBitCells(BitCell* cells, long long val, ImVec4 onCol, ImVec4 offCol, bool animate=true)
{
    uint32_t u=(uint32_t)(val&0xFFFFFFFF);
    for(int i=0;i<32;++i)
    {
        bool b=(u>>(31-i))&1;
        ImVec4 target=b?onCol:offCol;
        if(animate) cells[i].bg.SetTarget(target);
        else cells[i].bg.SetImmediate(target);
    }
}

static void FlipBit(BitCell* cells, int bitIdx, long long& val, ImVec4 onCol, ImVec4 offCol)
{
    // bitIdx 0=MSB … 31=LSB
    int shift=31-bitIdx;
    val^=(1LL<<shift);
    bool b=(val>>shift)&1;
    cells[bitIdx].bg.SetTarget(b?onCol:offCol);
    cells[bitIdx].scale.SetImmediate(0.70f);
    cells[bitIdx].scale.SetTarget(1.0f);
    cells[bitIdx].flipTimer=0.25f;
}

static void UpdateBitCells(BitCell* cells, float dt)
{
    for(int i=0;i<32;++i)
    {
        cells[i].bg.Update(14.0f,dt);
        cells[i].scale.Update(18.0f,dt);
        if(cells[i].flipTimer>0) cells[i].flipTimer-=dt;
    }
}

static long long ApplyOp()
{
    switch(s_opIdx)
    {
        case 0: return s_A&s_B;
        case 1: return s_A|s_B;
        case 2: return s_A^s_B;
        case 3: return (long long)(int32_t)(~(uint32_t)s_A);
        case 4: return (long long)((uint32_t)s_A<<s_shift);
        case 5: return (long long)((uint32_t)s_A>>s_shift);
        default: return 0;
    }
}

// ── 32-bit interactive display ────────────────────────────────────────────────
// Returns updated value if any bit was clicked
static long long DrawBitRow(const char* id, BitCell* cells, long long val,
    bool interactive, float dt, ImVec4 onCol, ImVec4 offCol)
{
    (void)dt;
    const float SZ=18.0f, GAP=2.0f, GRPGAP=6.0f;
    ImDrawList* dl=ImGui::GetWindowDrawList();
    ImVec2 orig=ImGui::GetCursorScreenPos();
    long long newVal=val;

    for(int i=0;i<32;++i)
    {
        int grp=i/8;
        float xOff=(float)i*(SZ+GAP)+(float)grp*GRPGAP;
        float x=orig.x+xOff, y=orig.y;
        float sc=cells[i].scale.Get();
        float cx=x+SZ*0.5f, cy=y+SZ*0.5f;
        float hw=SZ*sc*0.5f;

        ImVec4 bgv=cells[i].bg.Get();
        if(interactive && ImGui::IsMouseHoveringRect(ImVec2(x,y),ImVec2(x+SZ,y+SZ)))
            bgv=LerpColor(bgv,ImVec4(1,1,1,1),0.15f);

        dl->AddRectFilled(ImVec2(cx-hw,cy-hw),ImVec2(cx+hw,cy+hw),Theme::U32(bgv),3.0f*sc);

        bool bitSet=(newVal>>(31-i))&1;
        const char* lbl=bitSet?"1":"0";
        ImVec2 ts=ImGui::CalcTextSize(lbl);
        dl->AddText(ImVec2(cx-ts.x*0.5f,cy-ts.y*0.5f),IM_COL32(220,235,255,255),lbl);

        if(interactive && ImGui::IsMouseHoveringRect(ImVec2(x,y),ImVec2(x+SZ,y+SZ))
            && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        {
            FlipBit(cells,i,newVal,onCol,offCol);
        }

        // Invisible button to capture ID properly
        ImGui::SetCursorScreenPos(ImVec2(x,y));
        char btnId[32]; snprintf(btnId,sizeof(btnId),"##b%s%d",id,i);
        ImGui::InvisibleButton(btnId,ImVec2(SZ,SZ));
    }

    // Advance cursor past the row
    float totalW=32*(SZ+GAP)+4*GRPGAP;
    ImGui::SetCursorScreenPos(ImVec2(orig.x,orig.y+SZ+4.0f));
    ImGui::Dummy(ImVec2(totalW,0));
    return newVal;
}

// ── Public ────────────────────────────────────────────────────────────────────
void BitPlayground_Reset()
{
    snprintf(s_aBuf,sizeof(s_aBuf),"42"); snprintf(s_bBuf,sizeof(s_bBuf),"27");
    s_A=42; s_B=27; s_opIdx=0; s_shift=1;
    InitBitCells(s_bitsA,s_A,Theme::BIT_ON,Theme::BIT_OFF);
    InitBitCells(s_bitsB,s_B,Theme::BIT_ON,Theme::BIT_OFF);
    long long res=ApplyOp();
    InitBitCells(s_bitsRes,res,Theme::WithAlpha(Theme::ACCENT_BITS,0.85f),Theme::BIT_OFF);
    snprintf(s_trickBuf,sizeof(s_trickBuf),"16"); s_trickN=16; s_trickFlash=0; s_trickRun=false;
    s_badgeInited=false; s_badgeSlide.SetImmediate(60.0f); s_badgeAlpha.SetImmediate(0.0f);
}

void BitPlayground_Render(float dt)
{
    // First frame init
    static bool once=false;
    if(!once){ BitPlayground_Reset(); once=true; }

    if(!s_badgeInited)
    {
        s_badgeSlide.SetImmediate(60.0f); s_badgeSlide.SetTarget(0.0f);
        s_badgeAlpha.SetImmediate(0.0f);  s_badgeAlpha.SetTarget(1.0f);
        s_badgeInited=true;
    }
    s_badgeSlide.Update(8.0f,dt); s_badgeAlpha.Update(8.0f,dt);

    UpdateBitCells(s_bitsA,dt); UpdateBitCells(s_bitsB,dt); UpdateBitCells(s_bitsRes,dt);
    if(s_trickFlash>0) s_trickFlash-=dt;

    // ── Header ───────────────────────────────────────────────────────────────
    ImDrawList* dl=ImGui::GetWindowDrawList();
    ImVec2 wp=ImGui::GetWindowPos(); float ww=ImGui::GetWindowWidth(), hdrH=70.0f;
    dl->AddRectFilled(wp,ImVec2(wp.x+ww,wp.y+hdrH),Theme::U32A(Theme::ACCENT_BITS,0.07f));
    dl->AddLine(ImVec2(wp.x,wp.y+hdrH-1),ImVec2(wp.x+ww,wp.y+hdrH-1),Theme::U32A(Theme::ACCENT_BITS,0.50f),2.0f);

    ImGui::SetCursorPos(ImVec2(16,12));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::ACCENT_BITS);
    ImGui::SetWindowFontScale(1.30f); ImGui::Text("Bit Manipulation Playground"); ImGui::SetWindowFontScale(1.0f);
    ImGui::PopStyleColor();
    ImGui::SetCursorPos(ImVec2(16,40));
    ImGui::PushStyleColor(ImGuiCol_Text, Theme::COLOR_TEXT_DIM);
    ImGui::TextUnformatted("Click bits to flip  ·  Live operation results  ·  Bit tricks");
    ImGui::PopStyleColor();

    {
        const char* badge="O(1) all ops";
        ImVec2 ts=ImGui::CalcTextSize(badge);
        float bw=ts.x+20,bh=22,bx=wp.x+ww-bw-16-s_badgeSlide.Get(),by=wp.y+24,ba=s_badgeAlpha.Get();
        dl->AddRectFilled(ImVec2(bx,by),ImVec2(bx+bw,by+bh),Theme::U32A(Theme::ACCENT_BITS,0.18f*ba),11.0f);
        dl->AddRect(ImVec2(bx,by),ImVec2(bx+bw,by+bh),Theme::U32A(Theme::ACCENT_BITS,0.60f*ba),11.0f,0,1.5f);
        dl->AddText(ImVec2(bx+10,by+(bh-ts.y)*0.5f),Theme::U32A(Theme::ACCENT_BITS,ba),badge);
    }

    ImGui::SetCursorPosY(hdrH+12.0f); ImGui::SetCursorPosX(16.0f);

    // ── Input A ──────────────────────────────────────────────────────────────
    ImGui::Text("A ="); ImGui::SameLine();
    ImGui::SetNextItemWidth(100.0f);
    if(ImGui::InputText("##BA",s_aBuf,sizeof(s_aBuf),ImGuiInputTextFlags_CharsDecimal))
    { try{s_A=std::stoll(s_aBuf);}catch(...){s_A=0;} SetBitCells(s_bitsA,s_A,Theme::BIT_ON,Theme::BIT_OFF); }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text,Theme::COLOR_TEXT_DIM);
    ImGui::Text("0x%08llX   bin:", s_A&0xFFFFFFFF); ImGui::PopStyleColor();
    ImGui::SetCursorPosX(16.0f);
    {
        long long newA=DrawBitRow("A",s_bitsA,s_A,true,dt,Theme::BIT_ON,Theme::BIT_OFF);
        if(newA!=s_A){ s_A=newA; snprintf(s_aBuf,sizeof(s_aBuf),"%lld",s_A); }
    }

    ImGui::Spacing();

    // ── Input B ──────────────────────────────────────────────────────────────
    ImGui::SetCursorPosX(16.0f);
    ImGui::Text("B ="); ImGui::SameLine();
    ImGui::SetNextItemWidth(100.0f);
    if(ImGui::InputText("##BB",s_bBuf,sizeof(s_bBuf),ImGuiInputTextFlags_CharsDecimal))
    { try{s_B=std::stoll(s_bBuf);}catch(...){s_B=0;} SetBitCells(s_bitsB,s_B,Theme::BIT_ON,Theme::BIT_OFF); }
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text,Theme::COLOR_TEXT_DIM);
    ImGui::Text("0x%08llX   bin:", s_B&0xFFFFFFFF); ImGui::PopStyleColor();
    ImGui::SetCursorPosX(16.0f);
    {
        long long newB=DrawBitRow("B",s_bitsB,s_B,true,dt,Theme::BIT_ON,Theme::BIT_OFF);
        if(newB!=s_B){ s_B=newB; snprintf(s_bBuf,sizeof(s_bBuf),"%lld",s_B); }
    }

    ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();

    // ── Operation buttons ─────────────────────────────────────────────────────
    ImGui::Text("Operation:"); ImGui::SameLine();
    for(int i=0;i<6;++i)
    {
        bool active=(s_opIdx==i);
        if(active) ImGui::PushStyleColor(ImGuiCol_Button, Theme::U32(Theme::WithAlpha(Theme::ACCENT_BITS,0.55f)));
        if(ImGui::Button(s_opNames[i])) s_opIdx=i;
        if(active) ImGui::PopStyleColor();
        if(i<5) ImGui::SameLine();
    }
    if(s_opIdx>=4)
    {
        ImGui::SameLine(); ImGui::Text("n ="); ImGui::SameLine();
        ImGui::SetNextItemWidth(60.0f); ImGui::SliderInt("##SHN",&s_shift,1,31);
    }

    // Compute result
    long long res=ApplyOp();
    SetBitCells(s_bitsRes,res,Theme::WithAlpha(Theme::ACCENT_BITS,0.85f),Theme::BIT_OFF,true);

    // Result row
    ImGui::Spacing();
    ImGui::PushStyleColor(ImGuiCol_Text,Theme::ACCENT_BITS);
    ImGui::Text("Result  (%s):", s_opNames[s_opIdx]);
    ImGui::PopStyleColor();
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Text,Theme::COLOR_TEXT_DIM);
    ImGui::Text("= %lld  (0x%08llX)", res, res&0xFFFFFFFF);
    ImGui::PopStyleColor();
    ImGui::SetCursorPosX(16.0f);
    DrawBitRow("Res",s_bitsRes,res,false,dt,Theme::WithAlpha(Theme::ACCENT_BITS,0.85f),Theme::BIT_OFF);

    ImGui::Spacing(); ImGui::Separator(); ImGui::Spacing();

    // ── Bit Tricks ────────────────────────────────────────────────────────────
    ImGui::Text("Bit Tricks  (N ="); ImGui::SameLine();
    ImGui::SetNextItemWidth(90.0f);
    if(ImGui::InputText("##TN",s_trickBuf,sizeof(s_trickBuf),ImGuiInputTextFlags_CharsDecimal))
    { try{s_trickN=std::stoll(s_trickBuf);}catch(...){s_trickN=0;} s_trickRun=false; }
    ImGui::SameLine(); ImGui::Text(")");
    ImGui::SameLine();
    ImGui::PushStyleColor(ImGuiCol_Button,       Theme::U32(Theme::Dim(Theme::ACCENT_BITS,0.25f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::U32(Theme::Dim(Theme::ACCENT_BITS,0.40f)));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,  Theme::U32(Theme::ACCENT_BITS));
    if(ImGui::Button("Run All Tricks")) { s_trickRun=true; s_trickFlash=0.6f; s_trickIsPow2=(s_trickN>0)&&((s_trickN&(s_trickN-1))==0); }
    ImGui::PopStyleColor(3);

    long long N=s_trickN;
    float flash=s_trickFlash>0?FlashIntensity(s_trickFlash,0.6f):0.0f;

    ImGui::BeginChild("##TricksScroll",ImVec2(0,230),false);

    auto TrickRow=[&](const char* title, const char* formula, long long tVal, bool isBool=false, bool boolVal=false)
    {
        ImGui::PushStyleColor(ImGuiCol_ChildBg,Theme::BG_CARD);
        ImGui::BeginChild(title,ImVec2(0,56),true);
        ImGui::PushStyleColor(ImGuiCol_Text,Theme::ACCENT_BITS);
        ImGui::Text("%s", title); ImGui::PopStyleColor();
        ImGui::SameLine(220.0f);
        ImGui::PushStyleColor(ImGuiCol_Text,Theme::COLOR_TEXT_DIM);
        ImGui::Text("%s",formula); ImGui::PopStyleColor();
        if(s_trickRun)
        {
            ImVec4 col=LerpColor(Theme::COLOR_SUCCESS,ImVec4(1,1,1,1),flash*0.4f);
            if(isBool)
                ImGui::TextColored(boolVal?col:Theme::COLOR_ERROR,
                    "%s  (value: %lld)", boolVal?"✓ TRUE":"✗ FALSE", tVal);
            else
                ImGui::TextColored(col,"= %lld  (0x%llX)", tVal, (unsigned long long)(tVal&0xFFFFFFFF));
        }
        else ImGui::TextDisabled("Click 'Run All Tricks' to evaluate");
        ImGui::EndChild(); ImGui::PopStyleColor();
        ImGui::Spacing();
    };

    bool pow2 = (N>0)&&((N&(N-1))==0);
    TrickRow("Power of 2 Check","n & (n-1) == 0", N&(N-1), true, pow2);
    TrickRow("Count Set Bits (popcount)","__builtin_popcount(N)", __builtin_popcount((unsigned)(N&0xFFFFFFFF)));
    TrickRow("Isolate Lowest Set Bit","n & (-n)", N&(-N));
    TrickRow("Turn Off Rightmost 1-bit","n & (n-1)", N&(N-1));

    // XOR swap
    long long tA=s_A, tB=s_B;
    tA^=tB; tB^=tA; tA^=tB;
    ImGui::PushStyleColor(ImGuiCol_ChildBg,Theme::BG_CARD);
    ImGui::BeginChild("##XSwap",ImVec2(0,56),true);
    ImGui::PushStyleColor(ImGuiCol_Text,Theme::ACCENT_BITS);
    ImGui::Text("XOR Swap of A and B"); ImGui::PopStyleColor();
    ImGui::SameLine(220.0f);
    ImGui::PushStyleColor(ImGuiCol_Text,Theme::COLOR_TEXT_DIM);
    ImGui::Text("A^=B; B^=A; A^=B;"); ImGui::PopStyleColor();
    if(s_trickRun)
        ImGui::TextColored(LerpColor(Theme::COLOR_SUCCESS,ImVec4(1,1,1,1),flash*0.4f),
            "A=%lld → B, B=%lld → A  (no temp variable)", s_A, s_B);
    else ImGui::TextDisabled("Click 'Run All Tricks' to evaluate");
    ImGui::EndChild(); ImGui::PopStyleColor();

    ImGui::EndChild(); // TricksScroll

    ImGui::Spacing(); ImGui::Separator();
    if(ImGui::TreeNode("About bit manipulation"))
    {
        ImGui::TextWrapped("Bitwise ops run in a single CPU instruction — O(1) and "
            "extremely fast. Common patterns: parity (x&1), power-of-2 (x&x-1==0), "
            "fast mod 2^k (x&(2^k-1)), bitmask sets, and branch-free tricks.");
        ImGui::TreePop();
    }
}
