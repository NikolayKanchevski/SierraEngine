//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include "SierraEngine.slang"

struct PushConstant
{
    float exposure;
};
SIERRA_PUSH_CONSTANT(PushConstant, pushConstant);

SIERRA_INPUT_ATTACHMENT(float4, sceneColorInput, 0);

struct VertexOutput
{
    float4 position : SV_Position;
};

[shader("fragment")]
float4 fragmentMain(const VertexOutput input) : SV_Target
{
    const float3 sceneColor = sceneColorInput.SubpassLoad().rgb * pushConstant.exposure;
    const float3 displayColor = GetSRGB(GetACESFilmic(sceneColor));

    // Take luma of the encoded color, as FXAA's thresholds are meant for perceived brightness
    return float4(displayColor, GetLuma(displayColor));
}
