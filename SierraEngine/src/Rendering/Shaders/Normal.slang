//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

[[NoDiscard]] f32x3 GetWorldNormal(const f32x3 normal, const f32x4x4 model)
{
    // Rows of the cofactor matrix are proportional to those of the inverse transpose, which keeps normals perpendicular under non-uniform scale
    const f32x3x3 linear = f32x3x3(model[0].xyz, model[1].xyz, model[2].xyz);
    const f32x3x3 cofactor = f32x3x3(cross(linear[1], linear[2]), cross(linear[2], linear[0]), cross(linear[0], linear[1]));

    return mul(cofactor, normal) * sign(dot(linear[0], cofactor[0]));
}

[[NoDiscard]] f32x4 GetWorldTangent(const f32x4 tangent, const f32x4x4 model)
{
    // Mirroring flips which way the bitangent rebuilt from normal and tangent faces, so handedness flips along with it
    const f32x3x3 linear = f32x3x3(model[0].xyz, model[1].xyz, model[2].xyz);
    return f32x4(mul(model, f32x4(tangent.xyz, 0.0)).xyz, tangent.w * sign(determinant(linear)));
}
