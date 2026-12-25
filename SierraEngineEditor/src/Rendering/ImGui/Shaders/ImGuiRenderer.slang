//
// Created by Nikolay Kanchevski on 18.11.26.
//

#include "ImGui.slang"

struct VertexInput
{
    f32x2 position;
    f32x2 UV;
    f32x4 color;
};

struct VertexOutput
{
    f32x4 position : SV_Position;
    f32x4 color;
    f32x2 UV;
};

[shader("vertex")]
VertexOutput vertexMain(const VertexInput input, uniform PushConstant pushConstant)
{
    VertexOutput output;
    output.position = f32x4(f32x2(-1.0, 1.0) + pushConstant.scale * input.position, 0.0, 1.0);
    output.color = input.color;
    output.UV = input.UV;
    return output;
}

[shader("fragment")]
f32x4 fragmentMain(const VertexOutput input, uniform PushConstant pushConstant) : SV_Target
{
    return input.color * pushConstant.sampler.Sample(pushConstant.texture, input.UV);
}
