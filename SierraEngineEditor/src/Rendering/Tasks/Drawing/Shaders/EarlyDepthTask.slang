//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include <SierraEngine/SierraEngine.slang>

#include "EarlyDepth.slang"

struct VertexInput
{
    f32x3 position;
};

struct VertexOutput
{
    f32x4 position : SV_Position;
};

[shader("vertex")]
VertexOutput vertexMain(const VertexInput input, uniform EarlyDepthPushConstant pushConstant)
{
    const SceneData scene = pushConstant.scene.ReadAs<SceneData>();
    const f32x4x4 model = scene.meshes.ReadAs<MeshData>(pushConstant.meshIndex).model;

    VertexOutput output = { };
    output.position = GetWorldPosition(input.position, model, scene.views[pushConstant.viewIndex].viewProjection);
    return output;
}