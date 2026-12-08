//
// Created by Nikolay Kanchevski on 06.04.24.
//

#pragma once

#include <cstdint>
#include <Sierra/src/Core/Types.h>

// #define IMGUI_DISABLE_OBSOLETE_FUNCTIONS // Editor UI code still uses some functions ImGui has obsoleted (the renderer does not)
#define IMGUI_DEFINE_MATH_OPERATORS

#define IM_VEC2_CLASS_EXTRA                                                                           \
    ImVec2(const f32x2 other) noexcept { x = other.x; y = other.y; }                                \
    operator f32x2() const noexcept { return f32x2(x, y); }

#define IM_VEC4_CLASS_EXTRA                                                                           \
    ImVec4(const f32x4 other) noexcept { x = other.x; y = other.y; z = other.z; w = other.w; }      \
    operator f32x4() const noexcept { return f32x4(x, y, z, w); }

#define ImTextureID uint64_t
#define ImTextureID_Invalid ((ImTextureID)-1) // Texture IDs are resource table slots, where 0 is a valid one
#define ImDrawIdx uint32_t