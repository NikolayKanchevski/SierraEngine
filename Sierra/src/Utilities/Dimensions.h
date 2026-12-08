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
        u32 width = 0;
        u32 height = 0;

        /* --- OPERATORS --- */
        [[nodiscard]] constexpr auto operator<=>(const Dimensions2D&) const = default;

        [[nodiscard]] constexpr operator Dimensions3D() const;
    };

    struct Dimensions3D
    {
        u32 width = 0;
        u32 height = 0;
        u32 depth = 1;

        /* --- OPERATORS --- */
        [[nodiscard]] constexpr auto operator<=>(const Dimensions3D&) const = default;

        [[nodiscard]] constexpr operator Dimensions2D() const;
    };

    constexpr Dimensions2D::operator Dimensions3D() const
    {
        return { width, height, 1 };
    }

    constexpr Dimensions3D::operator Dimensions2D() const
    {
        return { width, height };
    }

}
