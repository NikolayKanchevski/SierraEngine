//
// Created by Nikolay Kanchevski on 30.07.23.
//

#pragma once

#include "Base.h"

namespace Sierra
{

    struct Version
    {
        u8 major = 0;
        u8 minor = 0;
        u8 patch = 0;

        /* --- OPERATORS --- */
        [[nodiscard]] constexpr auto operator<=>(const Version&) const noexcept = default;
    };

}