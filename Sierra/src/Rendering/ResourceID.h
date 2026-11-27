//
// Created by Nikolay Kanchevski on 9.03.24.
//

#pragma once

#include "../Core/Handle.hpp"

namespace Sierra
{

    using ResourceID = Handle<uint32>;

    /* --- CONCEPTS --- */
    template<typename T>
    concept ResourceIDType = std::is_base_of_v<ResourceID, T> && !std::is_same_v<ResourceID, T>;

}