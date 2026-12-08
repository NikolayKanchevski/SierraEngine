//
// Created by Nikolay Kanchevski on 02.09.23.
//

#include "RNG.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    RNG::RNG(const u64 seed) noexcept
        : generator(seed)
    {

    }

    /* --- SETTER METHODS --- */

    void RNG::SetSeed(const u64 seed) noexcept
    {
        generator.seed(seed);
    }

}