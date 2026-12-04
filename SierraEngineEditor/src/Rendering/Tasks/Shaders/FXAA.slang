//
// Created by Nikolay Kanchevski on 12.3.26.
//

#pragma once

#include "SierraEngine.slang"

enum class FXAAQuality : uint
{
    Low,
    Medium,
    Standard,
    High,
    Ultra
};
static const uint QUALITY_COUNT = (uint) FXAAQuality::Ultra + 1;

// Lowest contrast, which counts as an edge regardless of brightness (trims the algorithm from processing darks)
static const Array<float, QUALITY_COUNT> CONTRAST_THRESHOLDS = { 0.0833, 0.0833, 0.0833, 0.0625, 0.0312 };

// Lowest contrast, relative to the highest luminance around, which counts as an edge
static const Array<float, QUALITY_COUNT> RELATIVE_CONTRAST_THRESHOLDS = { 0.333, 0.250, 0.166, 0.125, 0.063 };

// Distances (in pixels) between the samples taken when searching for the ends of an edge, of which each quality takes a different amount
static const Array<float, 10> EDGE_STEPS = { 1.0, 1.5, 2.0, 2.0, 2.0, 2.0, 2.0, 2.0, 2.0, 4.0 };
static const Array<uint, QUALITY_COUNT> EDGE_STEP_COUNTS = { 3, 4, 6, 8, 10 };

// Distance (in pixels) past the last sample, at which an edge, whose end was not found, is guessed to end
static const Array<float, QUALITY_COUNT> EDGE_GUESSES = { 12.0, 12.0, 8.0, 8.0, 8.0 };

// Strength of sub-pixel blending, which smooths details thinner than a pixel (FXAA's default, as anything higher makes the image soft)
static const float SUBPIXEL_BLENDING = 0.75;

struct PushConstant
{
    uint imageID;
    uint samplerID;
    FXAAQuality quality;
};
SIERRA_PUSH_CONSTANT(PushConstant, pushConstant);

uint2 GetImageDimensions(const Texture2D image)
{
    uint2 dimensions;
    image.GetDimensions(dimensions.x, dimensions.y);

    return dimensions;
}

float2 GetImageTexelSize(const Texture2D image)
{
    const uint2 dimensions = GetImageDimensions(image);
    return 1.0 / float2(dimensions.x, dimensions.y);
}

float2 GetUVFromPosition(const float4 position, const float2 texelSize)
{
    return position.xy * texelSize;
}

// Input is tone-mapped and sRGB-encoded, so this gives perceived brightness (luma), which is what FXAA's thresholds are meant for
float GetLuma(const float3 color)
{
    return dot(color, float3(0.2126, 0.7152, 0.0722));
}

float SampleLuma(const Texture2D image, const SamplerState sampler, const float2 uv)
{
    return GetLuma(image.SampleLevel(sampler, uv, 0).rgb);
}

struct LuminanceArea
{
    float m, n, e, s, w;
    float ne, nw, se, sw;
    float highest, lowest, contrast;
};

// Sample direct neighbours, which are all that deciding whether to skip pixel needs
LuminanceArea SampleLuminanceCross(const Texture2D image, const SamplerState sampler, const float2 uv, const float centerLuminance)
{
    LuminanceArea l = { };
    l.m = centerLuminance;
    l.n = GetLuma(image.SampleLevel(sampler, uv, 0, int2( 0,  1)).rgb);
    l.e = GetLuma(image.SampleLevel(sampler, uv, 0, int2( 1,  0)).rgb);
    l.s = GetLuma(image.SampleLevel(sampler, uv, 0, int2( 0, -1)).rgb);
    l.w = GetLuma(image.SampleLevel(sampler, uv, 0, int2(-1,  0)).rgb);

    l.highest = max(l.m, max(max(l.n, l.e), max(l.s, l.w)));
    l.lowest = min(l.m, min(min(l.n, l.e), min(l.s, l.w)));
    l.contrast = l.highest - l.lowest;

    return l;
}

// Sample diagonal neighbours, which only pixels on an edge need
void SampleLuminanceCorners(const Texture2D image, const SamplerState sampler, const float2 uv, inout LuminanceArea l)
{
    l.ne = GetLuma(image.SampleLevel(sampler, uv, 0, int2( 1,  1)).rgb);
    l.nw = GetLuma(image.SampleLevel(sampler, uv, 0, int2(-1,  1)).rgb);
    l.se = GetLuma(image.SampleLevel(sampler, uv, 0, int2( 1, -1)).rgb);
    l.sw = GetLuma(image.SampleLevel(sampler, uv, 0, int2(-1, -1)).rgb);
}

bool SkipPixel(const LuminanceArea luminance)
{
    const uint quality = (uint) pushConstant.quality;
    const float threshold = max(CONTRAST_THRESHOLDS[quality], RELATIVE_CONTRAST_THRESHOLDS[quality] * luminance.highest);

    return luminance.contrast < threshold;
}

float CalculatePixelBlendFactor(const LuminanceArea luminance)
{
    // Weigh direct neighbours double, as corner pixels contribute less
    const float average = (2.0 * (luminance.n + luminance.e + luminance.s + luminance.w) + (luminance.ne + luminance.nw + luminance.se + luminance.sw)) / 12.0;

    // Normalize difference to the average (essentially a high-pass filter)
    const float filter = saturate(abs(average - luminance.m) / luminance.contrast);

    const float blendFactor = smoothstep(0.0, 1.0, filter);
    return blendFactor * blendFactor * SUBPIXEL_BLENDING;
}

struct Edge
{
    float2 normal;  // Step (in UV) across the edge, towards its side of higher contrast
    float2 tangent; // Step (in UV) along the edge
    float2 axis;    // Unit axis the edge runs along

    float oppositeLuminance;
    float gradient;
};

Edge DetermineEdge(const LuminanceArea l, const float2 texelSize)
{
    const float horizontal =
        abs(l.n + l.s - 2.0 * l.m) * 2.0 +
        abs(l.ne + l.se - 2.0 * l.e) +
        abs(l.nw + l.sw - 2.0 * l.w);

    const float vertical =
        abs(l.e + l.w - 2.0 * l.m) * 2.0 +
        abs(l.ne + l.nw - 2.0 * l.n) +
        abs(l.se + l.sw - 2.0 * l.s);

    const bool isHorizontal = horizontal >= vertical;

    // Determine whether to blend in positive or negative direction, which is towards the side, whose luminance differs most
    const float pLuminance = isHorizontal ? l.n : l.e;
    const float nLuminance = isHorizontal ? l.s : l.w;

    const float pGradient = abs(pLuminance - l.m);
    const float nGradient = abs(nLuminance - l.m);
    const bool isNegative = nGradient > pGradient;

    Edge edge = { };
    edge.axis = isHorizontal ? float2(1.0, 0.0) : float2(0.0, 1.0);
    edge.tangent = edge.axis * texelSize;
    edge.normal = (1.0 - edge.axis) * texelSize * (isNegative ? -1.0 : 1.0);

    edge.oppositeLuminance = isNegative ? nLuminance : pLuminance;
    edge.gradient = max(pGradient, nGradient);

    return edge;
}

float CalculateEdgeBlendFactor(const Texture2D image, const SamplerState sampler, const float2 uv, const LuminanceArea l, const Edge edge)
{
    const uint quality = (uint) pushConstant.quality;
    const uint stepCount = EDGE_STEP_COUNTS[quality];

    // Walk half a pixel across the edge, where bilinear filtering mixes both of its sides
    const float2 edgeUV = uv + edge.normal * 0.5;
    const float edgeLuminance = (l.m + edge.oppositeLuminance) * 0.5;
    const float gradientThreshold = edge.gradient * 0.25;

    float2 pUV = edgeUV + edge.tangent * EDGE_STEPS[0];
    float2 nUV = edgeUV - edge.tangent * EDGE_STEPS[0];

    float pLuminanceDelta = SampleLuma(image, sampler, pUV) - edgeLuminance;
    float nLuminanceDelta = SampleLuma(image, sampler, nUV) - edgeLuminance;

    bool pAtEnd = abs(pLuminanceDelta) >= gradientThreshold;
    bool nAtEnd = abs(nLuminanceDelta) >= gradientThreshold;

    // Search both directions together, until each has found the end of the edge
    for (uint i = 1; i < stepCount && !(pAtEnd && nAtEnd); i++)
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
    const float guess = EDGE_GUESSES[quality];
    pUV += edge.tangent * (pAtEnd ? 0.0 : guess);
    nUV -= edge.tangent * (nAtEnd ? 0.0 : guess);

    const float pDistance = dot(pUV - uv, edge.axis);
    const float nDistance = dot(uv - nUV, edge.axis);
    const bool isPCloser = pDistance <= nDistance;

    // Only blend, if pixel is on the side of the edge, which the closer end of it bends towards
    const bool deltaSign = (isPCloser ? pLuminanceDelta : nLuminanceDelta) >= 0.0;
    const bool centerSign = l.m - edgeLuminance >= 0.0;

    return deltaSign == centerSign ? 0.0 : 0.5 - min(pDistance, nDistance) / (pDistance + nDistance);
}

float4 ApplyFXAA(const Texture2D image, const SamplerState sampler, const float2 uv, const float2 texelSize)
{
    // Pixels without enough contrast around them are not on an edge, and keep the color already sampled
    const float3 center = image.SampleLevel(sampler, uv, 0).rgb;
    LuminanceArea luminance = SampleLuminanceCross(image, sampler, uv, GetLuma(center));
    if (SkipPixel(luminance)) return float4(center, 1.0);

    SampleLuminanceCorners(image, sampler, uv, luminance);
    const Edge edge = DetermineEdge(luminance, texelSize);

    const float pixelBlend = CalculatePixelBlendFactor(luminance);
    const float edgeBlend = CalculateEdgeBlendFactor(image, sampler, uv, luminance, edge);

    // Move sample across the edge, so bilinear filtering blends both of its sides
    return float4(image.SampleLevel(sampler, uv + edge.normal * max(pixelBlend, edgeBlend), 0).rgb, 1.0);
}

[shader("fragment")]
float4 fragmentMain(const float4 position : SV_Position) : SV_Target
{
    const Texture2D image = Sierra::GetSampledImage2D(pushConstant.imageID);
    const SamplerState sampler = Sierra::GetSampler(pushConstant.samplerID);

    // Dimensions are only queried once, as every offset of the algorithm is measured in pixels
    const float2 texelSize = GetImageTexelSize(image);
    return ApplyFXAA(image, sampler, GetUVFromPosition(position, texelSize), texelSize);
}
