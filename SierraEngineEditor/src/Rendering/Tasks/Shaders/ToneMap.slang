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
    const float4 sceneColor = sceneColorInput.SubpassLoad();
    return float4(GetSRGB(GetACESFilmic(sceneColor.rgb * pushConstant.exposure)), 1.0);
}
