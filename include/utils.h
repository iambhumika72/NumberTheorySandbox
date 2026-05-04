/*
 * File    : include/utils.h
 * Purpose : Shared math helpers, string utilities, and ImDrawList convenience
 *           functions used across all Number Theory Sandbox modules.
 * Author  : [Author Placeholder]
 */

#pragma once

#include <string>
#include <vector>
#include <cstdint>
#include <sstream>
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <utility>

// ─────────────────────────────────────────────────────────────────────────────
//  Forward declarations so this header works without pulling in imgui.h
//  (Only the .cpp files that include imgui.h will see the full definitions.)
// ─────────────────────────────────────────────────────────────────────────────
struct ImVec2;
struct ImVec4;
struct ImDrawList;
typedef unsigned int ImU32;

// ─────────────────────────────────────────────────────────────────────────────
//  Primality
// ─────────────────────────────────────────────────────────────────────────────
inline bool isPrime(long long n)
{
    if (n < 2) return false;
    if (n == 2) return true;
    if (n % 2 == 0) return false;
    for (long long i = 3; i * i <= n; i += 2)
        if (n % i == 0) return false;
    return true;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Number representations
// ─────────────────────────────────────────────────────────────────────────────
inline std::string toBinary(long long n, int bits = 32)
{
    uint64_t u = static_cast<uint64_t>(n);
    std::string result(bits, '0');
    for (int i = bits - 1; i >= 0; --i)
    {
        result[i] = (u & 1) ? '1' : '0';
        u >>= 1;
    }
    return result;
}

inline std::string toHex(long long n)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "0x%llX", static_cast<unsigned long long>(n));
    return buf;
}

// ─────────────────────────────────────────────────────────────────────────────
//  GCD / Extended GCD
// ─────────────────────────────────────────────────────────────────────────────
inline long long gcd(long long a, long long b)
{
    while (b != 0) { a %= b; std::swap(a, b); }
    return (a < 0) ? -a : a;
}

// Returns {x, y} such that a*x + b*y = gcd(a,b)
inline std::pair<long long, long long> extendedGcd(long long a, long long b)
{
    if (b == 0) return {1, 0};
    auto [x1, y1] = extendedGcd(b, a % b);
    return {y1, x1 - (a / b) * y1};
}

// ─────────────────────────────────────────────────────────────────────────────
//  Array parsing
// ─────────────────────────────────────────────────────────────────────────────
inline std::vector<int> parseArray(const std::string& input)
{
    std::vector<int> result;
    std::istringstream ss(input);
    std::string token;
    while (ss >> token)
    {
        token.erase(std::remove(token.begin(), token.end(), ','), token.end());
        try { result.push_back(std::stoi(token)); } catch (...) {}
    }
    return result;
}

// ─────────────────────────────────────────────────────────────────────────────
//  ImVec4 color helpers — only defined when imgui.h is already included
// ─────────────────────────────────────────────────────────────────────────────
#ifdef IMGUI_VERSION

#include "imgui.h"

inline ImVec4 LerpColor(ImVec4 a, ImVec4 b, float t)
{
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return ImVec4(a.x + (b.x - a.x) * t,
                  a.y + (b.y - a.y) * t,
                  a.z + (b.z - a.z) * t,
                  a.w + (b.w - a.w) * t);
}

inline ImU32 ToImU32(ImVec4 col)
{
    return ImGui::ColorConvertFloat4ToU32(col);
}

inline ImU32 ToImU32Alpha(ImVec4 col, float alpha)
{
    col.w *= alpha;
    return ImGui::ColorConvertFloat4ToU32(col);
}

inline void DrawRoundedFilledRect(ImDrawList* dl, ImVec2 pos, ImVec2 size,
    float rounding, ImU32 col)
{
    dl->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y), col, rounding);
}

inline void DrawBorderRect(ImDrawList* dl, ImVec2 pos, ImVec2 size,
    float rounding, ImU32 col, float thickness = 1.5f)
{
    dl->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), col, rounding, 0, thickness);
}

inline void HelpMarker(const char* desc)
{
    ImGui::TextDisabled("(?)");
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
    {
        ImGui::BeginTooltip();
        ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
        ImGui::TextUnformatted(desc);
        ImGui::PopTextWrapPos();
        ImGui::EndTooltip();
    }
}

#endif // IMGUI_VERSION
