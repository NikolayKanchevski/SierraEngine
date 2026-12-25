//
// Created by Nikolay Kanchevski on 25.12.26.
//

#pragma once

#include <Sierra/Sierra.slang>

struct PushConstant
{
    Sierra::ShaderImage2D texture;
    Sierra::ShaderSampler sampler;
    f32x2 scale;
};