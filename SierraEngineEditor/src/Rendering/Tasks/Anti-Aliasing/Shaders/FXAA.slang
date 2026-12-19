//
// Created by Nikolay Kanchevski on 12.3.26.
//

#pragma once

#include "SierraEngine.slang"

enum class FXAAQuality : u32
{
    Low,
    Medium,
    Standard,
    High,
    Ultra
};
static const u32 QUALITY_COUNT = (u32) FXAAQuality::Ultra + 1;

// Lowest contrast, which counts as an edge regardless of brightness (trims the algorithm from processing darks)
static const Array<f32, QUALITY_COUNT> CONTRAST_THRESHOLDS = { 0.0833, 0.0833, 0.0833, 0.0625, 0.0312 };

// Lowest contrast, relative to the highest luminance around, which counts as an edge
static const Array<f32, QUALITY_COUNT> RELATIVE_CONTRAST_THRESHOLDS = { 0.333, 0.250, 0.166, 0.125, 0.063 };

// Distances (in pixels) between the samples taken when searching for the ends of an edge, of which each quality takes a different amount
static const Array<f32, 10> EDGE_STEPS = { 1.0, 1.5, 2.0, 2.0, 2.0, 2.0, 2.0, 2.0, 2.0, 4.0 };
static const Array<u32, QUALITY_COUNT> EDGE_STEP_COUNTS = { 3, 4, 6, 8, 10 };

// Distance (in pixels) past the last sample, at which an edge, whose end was not found, is guessed to end
static const Array<f32, QUALITY_COUNT> EDGE_GUESSES = { 12.0, 12.0, 8.0, 8.0, 8.0 };

// Strength of sub-pixel blending, which smooths details thinner than a pixel (FXAA's default, as anything higher makes the image soft)
static const f32 SUBPIXEL_BLENDING = 0.75;

struct PushConstant
{
    u32 imageID;
    u32 samplerID;
    FXAAQuality quality;
};
SIERRA_PUSH_CONSTANT(PushConstant);

u32x2 GetImageDimensions(const Texture2D image)
{
    u32x2 dimensions;
    image.GetDimensions(dimensions.x, dimensions.y);

    return dimensions;
}

f32x2 GetImageTexelSize(const Texture2D image)
{
    const u32x2 dimensions = GetImageDimensions(image);
    return 1.0 / f32x2(dimensions.x, dimensions.y);
}

f32x2 GetUVFromPosition(const f32x4 position, const f32x2 texelSize)
{
    return position.xy * texelSize;
}

// Tone mapping stores luma within the alpha channel
f32 SampleLuma(const Texture2D image, const SamplerState sampler, const f32x2 uv)
{
    return image.SampleLevel(sampler, uv, 0).a;
}

struct LuminanceArea
{
    f32 m, n, e, s, w;
    f32 ne, nw, se, sw;
    f32 highest, lowest, contrast;
};

// Gather direct neighbours, which are all that deciding whether to skip pixel needs, along with two of the diagonal ones
LuminanceArea GatherLuminanceCross(const Texture2D image, const SamplerState sampler, const f32x2 uv, const f32x2 texelSize)
{
    // Gather at texel corners, so rounding cannot shift which 2x2 texels get returned as [(0, 1), (1, 1), (1, 0), (0, 0)]
    const f32x4 positive = image.GatherAlpha(sampler, uv + texelSize * 0.5);
    const f32x4 negative = image.GatherAlpha(sampler, uv - texelSize * 0.5);

    LuminanceArea l = { };
    l.m = positive.w;
    l.n = positive.x;
    l.e = positive.z;
    l.s = negative.z;
    l.w = negative.x;
    l.ne = positive.y;
    l.sw = negative.w;

    l.highest = max(l.m, max(max(l.n, l.e), max(l.s, l.w)));
    l.lowest = min(l.m, min(min(l.n, l.e), min(l.s, l.w)));
    l.contrast = l.highest - l.lowest;

    return l;
}

// Sample remaining diagonal neighbours, which only pixels on an edge need
void SampleLuminanceCorners(const Texture2D image, const SamplerState sampler, const f32x2 uv, inout LuminanceArea l)
{
    l.nw = image.SampleLevel(sampler, uv, 0, i32x2(-1,  1)).a;
    l.se = image.SampleLevel(sampler, uv, 0, i32x2( 1, -1)).a;
}

bool SkipPixel(const LuminanceArea luminance)
{
    const u32 quality = (u32) pushConstant.quality;
    const f32 threshold = max(CONTRAST_THRESHOLDS[quality], RELATIVE_CONTRAST_THRESHOLDS[quality] * luminance.highest);

    return luminance.contrast < threshold;
}

f32 CalculatePixelBlendFactor(const LuminanceArea luminance)
{
    // Weigh direct neighbours double, as corner pixels contribute less
    const f32 average = (2.0 * (luminance.n + luminance.e + luminance.s + luminance.w) + (luminance.ne + luminance.nw + luminance.se + luminance.sw)) / 12.0;

    // Normalize difference to the average (essentially a high-pass filter)
    const f32 filter = saturate(abs(average - luminance.m) / luminance.contrast);

    const f32 blendFactor = smoothstep(0.0, 1.0, filter);
    return blendFactor * blendFactor * SUBPIXEL_BLENDING;
}

struct Edge
{
    f32x2 normal;  // Step (in UV) across the edge, towards its side of higher contrast
    f32x2 tangent; // Step (in UV) along the edge
    f32x2 axis;    // Unit axis the edge runs along

    f32 oppositeLuminance;
    f32 gradient;
};

Edge DetermineEdge(const LuminanceArea l, const f32x2 texelSize)
{
    const f32 horizontal =
        abs(l.n + l.s - 2.0 * l.m) * 2.0 +
        abs(l.ne + l.se - 2.0 * l.e) +
        abs(l.nw + l.sw - 2.0 * l.w);

    const f32 vertical =
        abs(l.e + l.w - 2.0 * l.m) * 2.0 +
        abs(l.ne + l.nw - 2.0 * l.n) +
        abs(l.se + l.sw - 2.0 * l.s);

    const bool isHorizontal = horizontal >= vertical;

    // Determine whether to blend in positive or negative direction, which is towards the side, whose luminance differs most
    const f32 pLuminance = isHorizontal ? l.n : l.e;
    const f32 nLuminance = isHorizontal ? l.s : l.w;

    const f32 pGradient = abs(pLuminance - l.m);
    const f32 nGradient = abs(nLuminance - l.m);
    const bool isNegative = nGradient > pGradient;

    Edge edge = { };
    edge.axis = isHorizontal ? f32x2(1.0, 0.0) : f32x2(0.0, 1.0);
    edge.tangent = edge.axis * texelSize;
    edge.normal = (1.0 - edge.axis) * texelSize * (isNegative ? -1.0 : 1.0);

    edge.oppositeLuminance = isNegative ? nLuminance : pLuminance;
    edge.gradient = max(pGradient, nGradient);

    return edge;
}

f32 CalculateEdgeBlendFactor(const Texture2D image, const SamplerState sampler, const f32x2 uv, const LuminanceArea l, const Edge edge)
{
    const u32 quality = (u32) pushConstant.quality;
    const u32 stepCount = EDGE_STEP_COUNTS[quality];

    // Walk half a pixel across the edge, where bilinear filtering mixes both of its sides
    const f32x2 edgeUV = uv + edge.normal * 0.5;
    const f32 edgeLuminance = (l.m + edge.oppositeLuminance) * 0.5;
    const f32 gradientThreshold = edge.gradient * 0.25;

    f32x2 pUV = edgeUV + edge.tangent * EDGE_STEPS[0];
    f32x2 nUV = edgeUV - edge.tangent * EDGE_STEPS[0];

    f32 pLuminanceDelta = SampleLuma(image, sampler, pUV) - edgeLuminance;
    f32 nLuminanceDelta = SampleLuma(image, sampler, nUV) - edgeLuminance;

    bool pAtEnd = abs(pLuminanceDelta) >= gradientThreshold;
    bool nAtEnd = abs(nLuminanceDelta) >= gradientThreshold;

    // Search both directions together, until each has found the end of the edge
    for (u32 i = 1; i < stepCount && !(pAtEnd && nAtEnd); i++)
    {
        if (!pAtEnd)
        {
            pUV += edge.tangent * EDGE_STEPS[i];
            pLuminanceDelta = SampleLuma(image, sampler, pUV) - edgeLuminance;
            pAtEnd = abs(pLuminanceDelta) >= gradientThreshold;
        }

        if (!nAtEnd)
        {
            nUV -= edge.tangent * EDGE_STEPS[i];
            nLuminanceDelta = SampleLuma(image, sampler, nUV) - edgeLuminance;
            nAtEnd = abs(nLuminanceDelta) >= gradientThreshold;
        }
    }

    // Ends, which were not found, are guessed to lie further away
    const f32 guess = EDGE_GUESSES[quality];
    pUV += edge.tangent * (pAtEnd ? 0.0 : guess);
    nUV -= edge.tangent * (nAtEnd ? 0.0 : guess);

    const f32 pDistance = dot(pUV - uv, edge.axis);
    const f32 nDistance = dot(uv - nUV, edge.axis);
    const bool isPCloser = pDistance <= nDistance;

    // Only blend, if pixel is on the side of the edge, which the closer end of it bends towards
    const bool deltaSign = (isPCloser ? pLuminanceDelta : nLuminanceDelta) >= 0.0;
    const bool centerSign = l.m - edgeLuminance >= 0.0;

    return deltaSign == centerSign ? 0.0 : 0.5 - min(pDistance, nDistance) / (pDistance + nDistance);
}

f32x4 ApplyFXAA(const Texture2D image, const SamplerState sampler, const f32x2 uv, const f32x2 texelSize)
{
    // Pixels without enough contrast around them are not on an edge, and keep the color already sampled
    const f32x3 center = image.SampleLevel(sampler, uv, 0).rgb;
    LuminanceArea luminance = GatherLuminanceCross(image, sampler, uv, texelSize);
    if (SkipPixel(luminance)) return f32x4(center, 1.0);

    SampleLuminanceCorners(image, sampler, uv, luminance);
    const Edge edge = DetermineEdge(luminance, texelSize);

    const f32 pixelBlend = CalculatePixelBlendFactor(luminance);
    const f32 edgeBlend = CalculateEdgeBlendFactor(image, sampler, uv, luminance, edge);

    // Move sample across the edge, so bilinear filtering blends both of its sides
    return f32x4(image.SampleLevel(sampler, uv + edge.normal * max(pixelBlend, edgeBlend), 0).rgb, 1.0);
}

[shader("fragment")]
f32x4 fragmentMain(const f32x4 position : SV_Position) : SV_Target
{
    const Texture2D image = Sierra::GetSampledImage2D(pushConstant.imageID);
    const SamplerState sampler = Sierra::GetSampler(pushConstant.samplerID);

    // Dimensions are only queried once, as every offset of the algorithm is measured in pixels
    const f32x2 texelSize = GetImageTexelSize(image);
    return ApplyFXAA(image, sampler, GetUVFromPosition(position, texelSize), texelSize);
}
