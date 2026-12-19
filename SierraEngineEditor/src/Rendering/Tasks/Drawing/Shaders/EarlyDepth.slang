//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include "SierraEngine.slang"

#include "../../src/Rendering/Shaders/DrawScene.slang"

struct PushConstant
{
    u32 sceneStorageBufferID;
    u32 viewIndex;
    u32 meshIndex;
};
SIERRA_PUSH_CONSTANT(PushConstant);

struct VertexInput
{
    [[vk::location(0)]] f32x3 position;
};

struct VertexOutput
{
    f32x4 position : SV_Position;
};

[shader("vertex")]
VertexOutput vertexMain(const VertexInput input)
{
    const StructuredBuffer<SceneStorageBuffer> sceneBuffer = sceneStorageBuffers[pushConstant.sceneStorageBufferID];
    const f32x4x4 model = sceneBuffer[0].meshes[pushConstant.meshIndex].model;

    VertexOutput output = { };
    output.position = GetWorldPosition(input.position, model, sceneBuffer[0].views[pushConstant.viewIndex].viewProjection);
    return output;
}