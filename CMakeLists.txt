cmake_minimum_required(VERSION 3.20)
project(NumberTheorySandbox VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Output directory (exe lands in project root for easy access) ──────────────
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_SOURCE_DIR})

# ── Find GLFW ────────────────────────────────────────────────────────────────
find_package(glfw3 3.3 REQUIRED)

# ── ImGui sources ────────────────────────────────────────────────────────────
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/imgui)

set(IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

# ── Module sources ────────────────────────────────────────────────────────────
set(MODULE_SOURCES
    modules/sieve.cpp
    modules/binary_exp.cpp
    modules/xor_prefix.cpp
    modules/mod_inverse.cpp
    modules/bit_playground.cpp
)

# ── Executable ───────────────────────────────────────────────────────────────
add_executable(NumberTheorySandbox
    main.cpp
    ${IMGUI_SOURCES}
    ${MODULE_SOURCES}
)

# ── Include directories ───────────────────────────────────────────────────────
target_include_directories(NumberTheorySandbox PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/modules
    ${IMGUI_DIR}
    ${IMGUI_DIR}/backends
)

# ── Compiler flags ────────────────────────────────────────────────────────────
target_compile_options(NumberTheorySandbox PRIVATE
    -Wall
    -Wextra
    -Wno-unused-parameter
    -O2
)

# ── Link libraries (Windows) ──────────────────────────────────────────────────
target_link_libraries(NumberTheorySandbox PRIVATE
    glfw
    opengl32
    gdi32
    imm32
    dwmapi
)

# ── Windows Release: suppress console window ──────────────────────────────────
if(WIN32 AND CMAKE_BUILD_TYPE STREQUAL "Release")
    target_link_options(NumberTheorySandbox PRIVATE -mwindows)
endif()
