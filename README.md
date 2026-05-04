# Number Theory Sandbox — Creative Edition

An animated, interactive algorithm visualization tool for competitive programming concepts.
Built with C++17, Dear ImGui, GLFW3, and OpenGL 3.3.

---

## What is this?

Number Theory Sandbox is a **polished, animated desktop application** that brings five
core competitive-programming algorithms to life with real-time visualizations, step-by-step
animations, and complexity comparisons. It is designed to look like something a top-tier
CS student or game developer built — not a plain terminal tool.

Each module has its own color identity, animated transitions, a complexity badge, and
an interactive graph comparing growth rates.

```
┌──────────────────────┬──────────────────────────────────────────────────────┐
│  🔢 Number Theory    │  ⚡ Sieve of Eratosthenes         O(N log log N) ██  │
│     Sandbox          │  Find all primes up to N using elimination            │
├──────────────────────│──────────────────────────────────────────────────────│
│  ▶ Sieve             │                                                        │
│    Binary Exp        │  N: [===========●──────] 100                          │
│    XOR Prefix        │                                                        │
│    Mod Inverse       │  ┌──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┬──┐ │
│    Bit Playground    │  │2 │3 │4 │5 │6 │7 │8 │9 │10│11│12│...              │ │
├──────────────────────│  └──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┴──┘ │
│  60 FPS              │                                                        │
└──────────────────────┴──────────────────────────────────────────────────────┘
```

---

## Prerequisites

- **OS**: Windows 10/11
- **Toolchain**: MSYS2 UCRT64
- **Shell**: MSYS2 UCRT64 terminal

---

## Installation (MSYS2 UCRT64)

Open the **MSYS2 UCRT64** terminal and run:

```bash
pacman -Syu
pacman -S mingw-w64-ucrt-x86_64-gcc
pacman -S mingw-w64-ucrt-x86_64-cmake
pacman -S mingw-w64-ucrt-x86_64-glfw
pacman -S mingw-w64-ucrt-x86_64-make
git clone https://github.com/ocornut/imgui.git imgui
```

---

## Build

```bash
mkdir build && cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
mingw32-make -j4
./NumberTheorySandbox.exe
```

---

## Module Guide

### 1. Sieve of Eratosthenes (Cyan)
Drag the N slider to set the range. Click **Auto** to watch the elimination animate
step-by-step: the current prime glows, its multiples flash red then fade to gray.
Use **Step** to advance one prime at a time. The complexity graph shows O(N log log N)
vs O(N²) as you change N.

### 2. Binary Exponentiation (Green)
Enter base `a`, exponent `b`, and optional modulus `m`. A binary tree is drawn showing
the recursive squaring structure. The bit indicator row scans left-to-right highlighting
which bits trigger multiplications. Rows in the step table slide in one by one.

### 3. XOR Prefix Array (Amber)
Enter a space-separated array (up to 20 elements). Click **Build Prefix** to watch each
prefix value compute with its XOR formula floating above briefly. Enter L and R, then
**Run Query** to see the query range highlight and the two prefix positions pulse before
the result appears with a scale-up animation.

### 4. Modular Inverse (Purple)
Switch between Extended GCD and Fermat's Little Theorem tabs. GCD steps render as a
descending staircase that animates into view. Fermat's panel shows a primality check,
then delegates to the binary exponentiation trace. The verify line flashes green.

### 5. Bit Manipulation Playground (Red-Coral)
Click individual bits in the 32-bit A and B displays to flip them with a pop animation.
The operation result row updates live. The Bit Tricks section has "Try it" cards that
animate bit patterns appearing one-by-one when activated.

---

## Keyboard Shortcuts

| Key     | Action                        |
|---------|-------------------------------|
| `1`–`5` | Switch modules                |
| `Space` | Step / toggle auto-play       |
| `R`     | Reset current module          |
| `Enter` | Run / compute                 |

---

## Known Issues

- Grid visualization capped at N=200 for performance (larger N shows prime list only).
- Binary tree visualization limited to exponents ≤ 1023 for layout space.
- Fonts: app uses the built-in ImGui default font. Place `JetBrainsMono-Regular.ttf` and
  `JetBrainsMono-Bold.ttf` in a `fonts/` folder next to the exe for best results.
