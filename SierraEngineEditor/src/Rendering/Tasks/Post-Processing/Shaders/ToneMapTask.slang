//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include "ToneMap.slang"
#include <SierraEngine/SierraEngine.slang>

[[vk::input_attachment_index(0)]] [[vk::binding(0, Sierra::INPUT_ATTACHMENT_SET)]] SubpassInput<f32x4> sceneColorInput;

struct VertexOutput
{
    f32x4 position : SV_Position;
};

[shader("fragment")]
f32x4 fragmentMain(const VertexOutput input, uniform ToneMapPushConstant pushConstant) : SV_Target
{
    const f32x3 sceneColor = sceneColorInput.SubpassLoad().rgb * pushConstant.exposure;
    const f32x3 displayColor = GetSRGB(GetACESFilmic(sceneColor));

    // Take luma of the encoded color, as FXAA's thresholds are meant for perceived brightness
    return f32x4(displayColor, GetLuma(displayColor));
}
