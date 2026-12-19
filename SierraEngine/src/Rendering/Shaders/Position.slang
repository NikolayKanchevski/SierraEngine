//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

[[NoDiscard]] f32x4 GetWorldPosition(const f32x3 position, const f32x4x4 model, const f32x4x4 viewProjection)
{
    return mul(viewProjection, mul(model, f32x4(position, 1.0)));
}