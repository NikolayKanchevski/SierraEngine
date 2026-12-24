//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

#include <Sierra/Sierra.slang>

struct EarlyDepthPushConstant
{
    Sierra::ShaderStorageBuffer scene;
    u32 viewIndex = 0;
    u32 meshIndex = 0;
};