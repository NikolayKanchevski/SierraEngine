//
// Created by Nikolay Kanchevski on 09.03.24.
//

#pragma once

#include "../Core/Handle.hpp"

namespace Sierra
{

    /* --- TYPE DEFINITIONS --- */
    using DeviceResourceID = u32;

    using UniformBufferID = Handle<DeviceResourceID, struct UniformBufferIDTag>;
    using StorageBufferID = Handle<DeviceResourceID, struct StorageBufferIDTag>;
    using SampledImageID = Handle<DeviceResourceID, struct SampledImageIDTag>;
    using StorageImageID = Handle<DeviceResourceID, struct StorageImageIDTag>;
    using SamplerID = Handle<DeviceResourceID, struct SamplerIDTag>;

}