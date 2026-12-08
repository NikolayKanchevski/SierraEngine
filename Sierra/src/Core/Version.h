//
// Created by Nikolay Kanchevski on 30.07.23.
//

#pragma once

#include "Base.h"

namespace Sierra
{

    struct Version
    {
        uint8 major = 0;
        uint8 minor = 0;
        uint8 patch = 0;

        /* --- OPERATORS --- */
        [[nodiscard]] constexpr auto operator<=>(const Version&) const noexcept = default;
    };

}