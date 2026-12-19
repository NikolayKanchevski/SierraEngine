//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include "SierraEngine.slang"

struct PushConstant
{
    f32 exposure;
};
SIERRA_PUSH_CONSTANT(PushConstant);

SIERRA_INPUT_ATTACHMENT(f32x4, sceneColorInput, 0);

struct VertexOutput
{
    f32x4 position : SV_Position;
};

[shader("fragment")]
f32x4 fragmentMain(const VertexOutput input) : SV_Target
{
    const f32x3 sceneColor = sceneColorInput.SubpassLoad().rgb * pushConstant.exposure;
    const f32x3 displayColor = GetSRGB(GetACESFilmic(sceneColor));

    // Take luma of the encoded color, as FXAA's thresholds are meant for perceived brightness
    return f32x4(displayColor, GetLuma(displayColor));
}
