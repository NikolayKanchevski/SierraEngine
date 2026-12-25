//
// Created by Nikolay Kanchevski on 09.03.24.
//

#pragma once

#include "../Core/Base.h"

namespace Sierra
{

    /* --- TYPE DEFINITIONS --- */
    using DeviceResourceID = u32;

    enum class BufferID : DeviceResourceID { };
    enum class ImageID : DeviceResourceID { };
    enum class SamplerID : DeviceResourceID { };

}