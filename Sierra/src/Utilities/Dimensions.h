//
// Created by Nikolay Kanchevski on 28.11.26.
//

#pragma once

#include "../Core/Base.h"

namespace Sierra
{
    struct Dimensions3D;

    struct Dimensions2D
    {
        uint32 width = 0;
        uint32 height = 0;

        /* --- OPERATORS --- */
        [[nodiscard]] constexpr bool operator==(const Dimensions2D other) const noexcept { return width == other.width && height == other.height; }
        [[nodiscard]] constexpr bool operator!=(const Dimensions2D other) const noexcept { return !(*this == other); }

        [[nodiscard]] constexpr operator Dimensions3D() const noexcept;
    };

    struct Dimensions3D
    {
        uint32 width = 0;
        uint32 height = 0;
        uint32 depth = 1;

        /* --- OPERATORS --- */
        [[nodiscard]] constexpr bool operator==(const Dimensions3D other) const noexcept { return width == other.width && height == other.height && depth == other.depth; }
        [[nodiscard]] constexpr bool operator!=(const Dimensions3D other) const noexcept { return !(*this == other); }

        [[nodiscard]] constexpr operator Dimensions2D() const noexcept;
    };

    constexpr Dimensions2D::operator Dimensions3D() const noexcept
    {
        return { width, height, 1 };
    }

    constexpr Dimensions3D::operator Dimensions2D() const noexcept
    {
        return { width, height };
    }

}
