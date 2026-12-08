//
// Created by Nikolay Kanchevski on 03.12.26.
//

#pragma once

[[NoDiscard]] float GetLuma(const float3 color)
{
    return dot(color, float3(0.2126, 0.7152, 0.0722));
}

// Narkowicz's fit of the ACES filmic curve
[[NoDiscard]] float3 GetACESFilmic(const float3 color)
{
    return saturate((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14));
}

// Display images are not of an sRGB format, as the UNorm swapchains would then receive linear values
[[NoDiscard]] float3 GetSRGB(const float3 color)
{
    return select(color <= 0.0031308, color * 12.92, 1.055 * pow(color, 1.0 / 2.4) - 0.055);
}
