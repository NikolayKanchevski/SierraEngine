//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

#include <Sierra/Sierra.slang>

struct GeometryPushConstant
{
    Sierra::ShaderUniformBuffer scene;
    u32 viewIndex = 0;
};

struct LightingPushConstant
{
    Sierra::ShaderUniformBuffer scene;
    u32 viewIndex = 0;

    f32x3 ambientColor = { };
};