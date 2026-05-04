/*
 * File    : include/animator.h
 * Purpose : Animation state machine, lerp helpers, pulse/flash utilities,
 *           and AnimatedFloat / AnimatedColor structs.
 *           All animations are dt-based (framerate independent).
 * Author  : [Author Placeholder]
 */

#pragma once

#include <cmath>

// ─────────────────────────────────────────────────────────────────────────────
//  Forward declaration
// ─────────────────────────────────────────────────────────────────────────────
struct ImVec4;

// ─────────────────────────────────────────────────────────────────────────────
//  Core lerp helpers
// ─────────────────────────────────────────────────────────────────────────────

/// Smoothly move `current` toward `target` at `speed` units per second (exponential).
inline float AnimLerp(float current, float target, float speed, float dt)
{
    float diff = target - current;
    if (diff * diff < 1e-8f) return target;
    return current + diff * (1.0f - expf(-speed * dt));
}

/// Ease-in-out curve: t in [0,1] → smoother feel at ends.
inline float EaseInOut(float t)
{
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return t * t * (3.0f - 2.0f * t);
}

/// Ease-out (decelerate): useful for slide-in effects.
inline float EaseOut(float t)
{
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    return 1.0f - (1.0f - t) * (1.0f - t);
}

/// Pulse: oscillates between 0 and 1 over time. Requires ImGui::GetTime().
/// Defined below with the IMGUI_VERSION guard.

/// Linear clamp.
inline float Clamp01(float t) { return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); }

// ─────────────────────────────────────────────────────────────────────────────
//  AnimatedFloat
// ─────────────────────────────────────────────────────────────────────────────
struct AnimatedFloat
{
    float current = 0.0f;
    float target  = 0.0f;

    void  SetTarget(float t)              { target = t; }
    void  SetImmediate(float t)           { current = target = t; }
    void  Update(float speed, float dt)   { current = AnimLerp(current, target, speed, dt); }
    float Get() const                     { return current; }
    bool  NearTarget(float eps = 0.005f) const { return fabsf(current - target) < eps; }
};

// ─────────────────────────────────────────────────────────────────────────────
//  AnimatedColor (only usable when imgui.h has been included first)
// ─────────────────────────────────────────────────────────────────────────────
#ifdef IMGUI_VERSION

#include "imgui.h"

struct AnimatedColor
{
    ImVec4 current = {0,0,0,1};
    ImVec4 target  = {0,0,0,1};

    void SetTarget(ImVec4 t)    { target = t; }
    void SetImmediate(ImVec4 t) { current = target = t; }

    void Update(float speed, float dt)
    {
        current.x = AnimLerp(current.x, target.x, speed, dt);
        current.y = AnimLerp(current.y, target.y, speed, dt);
        current.z = AnimLerp(current.z, target.z, speed, dt);
        current.w = AnimLerp(current.w, target.w, speed, dt);
    }

    ImVec4 Get() const { return current; }
    ImU32  GetU32() const { return ImGui::ColorConvertFloat4ToU32(current); }
};

// ─────────────────────────────────────────────────────────────────────────────
//  Cell animation state (Sieve grid cells, XOR array boxes, etc.)
// ─────────────────────────────────────────────────────────────────────────────
struct CellAnim
{
    AnimatedColor bg;        // background color (lerps on state change)
    AnimatedFloat scaleX;    // for pop effect: briefly < 1.0 then back to 1.0
    AnimatedFloat scaleY;
    float         flashTimer = 0.0f; // counts down from flashDuration to 0

    void Reset(ImVec4 defaultColor)
    {
        bg.SetImmediate(defaultColor);
        scaleX.SetImmediate(1.0f);
        scaleY.SetImmediate(1.0f);
        flashTimer = 0.0f;
    }

    void Flash(float duration = 0.35f)
    {
        flashTimer = duration;
        scaleX.SetImmediate(0.85f);
        scaleX.SetTarget(1.0f);
        scaleY.SetImmediate(0.85f);
        scaleY.SetTarget(1.0f);
    }

    void Update(float dt, float speed = 14.0f)
    {
        bg.Update(speed, dt);
        scaleX.Update(speed, dt);
        scaleY.Update(speed, dt);
        if (flashTimer > 0.0f) flashTimer -= dt;
        if (flashTimer < 0.0f) flashTimer = 0.0f;
    }
};

// ─────────────────────────────────────────────────────────────────────────────
//  Pulse: oscillates 0→1→0 using a sine wave (requires GetTime)
// ─────────────────────────────────────────────────────────────────────────────
inline float Pulse(float speed = 2.0f)
{
    float t = (float)ImGui::GetTime();
    return (sinf(t * speed * 3.14159f) + 1.0f) * 0.5f;
}

/// Flash: returns 0..1 flash intensity based on a countdown timer.
inline float FlashIntensity(float timer, float duration)
{
    if (duration <= 0.0f || timer <= 0.0f) return 0.0f;
    return EaseOut(timer / duration);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Slide-in progress helper
//  Usage: call Advance() every frame; get normalized progress via Get()
// ─────────────────────────────────────────────────────────────────────────────
struct SlideTimer
{
    float elapsed  = 0.0f;
    float duration = 0.3f;
    bool  running  = false;

    void Start(float dur = 0.3f) { elapsed = 0.0f; duration = dur; running = true; }
    void Reset()                  { elapsed = 0.0f; running = false; }

    void Advance(float dt)
    {
        if (!running) return;
        elapsed += dt;
        if (elapsed >= duration) { elapsed = duration; running = false; }
    }

    // Normalized progress 0→1 with ease-out
    float Get() const
    {
        if (duration <= 0.0f) return 1.0f;
        return EaseOut(Clamp01(elapsed / duration));
    }

    bool Done() const { return elapsed >= duration; }
};

#endif // IMGUI_VERSION
