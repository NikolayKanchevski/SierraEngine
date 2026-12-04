//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

[[NoDiscard]] float4 GetWorldPosition(const float3 position, const float4x4 model, const float4x4 viewProjection)
{
    return mul(viewProjection, mul(model, float4(position, 1.0)));
}