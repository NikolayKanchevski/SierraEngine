//
// Created by Nikolay Kanchevski on 25.12.26.
//

#pragma once

#include <Sierra/Sierra.slang>

constexpr u32 FRUSTUM_CULL_THREAD_COUNT = 64;

struct FrustumCullPushConstant
{
    Sierra::ShaderUniformBuffer scene;
    Sierra::ShaderStorageBuffer inputDraws;
    Sierra::ShaderStorageBuffer outputDraws;

    u32 viewIndex = 0;
    u32 drawCount = 0;
};
