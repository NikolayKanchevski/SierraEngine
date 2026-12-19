//
// Created by Nikolay Kanchevski on 18.11.26.
//

#include "../../../Sierra/include/Sierra/Sierra.slang"

struct PushConstant
{
    u32 textureIndex;
    u32 samplerIndex;
    f32x2 scale;
};
SIERRA_PUSH_CONSTANT(PushConstant);

struct VertexInput
{
    [[vk::location(0)]] f32x2 position;
    [[vk::location(1)]] f32x2 UV;
    [[vk::location(2)]] f32x4 color;
};

struct VertexOutput
{
    f32x4 position : SV_Position;
    [[vk::location(0)]] f32x4 color;
    [[vk::location(1)]] f32x2 UV;
};

[shader("vertex")]
VertexOutput vertexMain(const VertexInput input)
{
    VertexOutput output;
    output.position = f32x4(f32x2(-1.0, 1.0) + pushConstant.scale * input.position, 0.0, 1.0);
    output.color = input.color;
    output.UV = input.UV;
    return output;
}

[shader("fragment")]
f32x4 fragmentMain(const VertexOutput input) : SV_Target
{
    return input.color * Sierra::GetSampledImage2D(pushConstant.textureIndex).Sample(Sierra::GetSampler(pushConstant.samplerIndex), input.UV);
}
