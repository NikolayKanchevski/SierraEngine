//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

[[NoDiscard]] float3 GetWorldNormal(const float3 normal, const float4x4 model)
{
    // Rows of the cofactor matrix are proportional to those of the inverse transpose, which keeps normals perpendicular under non-uniform scale
    const float3x3 linear = float3x3(model[0].xyz, model[1].xyz, model[2].xyz);
    const float3x3 cofactor = float3x3(cross(linear[1], linear[2]), cross(linear[2], linear[0]), cross(linear[0], linear[1]));

    return mul(cofactor, normal) * sign(dot(linear[0], cofactor[0]));
}