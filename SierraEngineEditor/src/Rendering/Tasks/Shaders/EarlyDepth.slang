//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include "SierraEngine.slang"

#include "../../Common/RenderScene.slang"

struct PushConstant
{
    uint sceneUniformBufferID;
    uint viewIndex;
    uint meshIndex;
    uint _;
};
[[vk::push_constant]] ConstantBuffer<PushConstant> pushConstant;

struct VertexInput
{
    [[vk::location(0)]] float3 position;
    [[vk::location(1)]] float3 normal;
    [[vk::location(2)]] float2 UV;
};

struct VertexOutput
{
    float4 position : SV_Position;
};

[shader("vertex")]
VertexOutput vertexMain(const VertexInput input)
{
    const ConstantBuffer<SceneUniformBuffer> scene = sceneUniformBuffers[pushConstant.sceneUniformBufferID];
    const float4x4 model = scene.meshes[pushConstant.meshIndex].model;

    VertexOutput output = { };
    output.position = GetWorldPosition(input.position, model, scene.views[pushConstant.viewIndex].viewProjection);
    return output;
}