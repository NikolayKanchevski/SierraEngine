//
// Created by Nikolay Kanchevski on 12.3.26.
//

#pragma once

#include <Sierra/Sierra.slang>

enum class FXAAQuality : u32
{
    Low,
    Medium,
    Standard,
    High,
    Ultra
};

struct FXAAPushConstant
{
    Sierra::ShaderImage2D image;
    Sierra::ShaderSampler sampler;
    FXAAQuality quality;
};