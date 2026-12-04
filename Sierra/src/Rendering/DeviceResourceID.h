//
// Created by Nikolay Kanchevski on 9.03.24.
//

#pragma once

#include "../Core/Handle.hpp"

namespace Sierra
{

    struct UniformBufferID : Handle<uint32> { };
    struct StorageBufferID : Handle<uint32> { };
    struct SampledImageID : Handle<uint32> { };
    struct StorageImageID : Handle<uint32> { };
    struct SamplerID : Handle<uint32> { };

}