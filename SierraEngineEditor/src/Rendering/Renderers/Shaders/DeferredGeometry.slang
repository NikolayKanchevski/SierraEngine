#include "DeferredCommon.slang"

struct PushConstant
{
    uint32 sceneUniformBufferID;
    uint32 objectIndex;
    uint32 viewIndex;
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
    [[vk::location(0)]] float3 normal;
    [[vk::location(1)]] float2 UV;
};

struct FragmentOutput
{
    float4 albedo : SV_Target0;
    float4 normalShininess : SV_Target1;
};

[shader("vertex")]
VertexOutput vertexMain(const VertexInput input)
{
    const ConstantBuffer<SceneUniformBuffer> scene = sceneUniformBuffers[pushConstant.sceneUniformBufferID];
    const float4x4 model = scene.objects[pushConstant.objectIndex].model;

    // Rows of the cofactor matrix are proportional to those of the inverse transpose, which keeps normals perpendicular under non-uniform scale
    const float3x3 linear = float3x3(model[0].xyz, model[1].xyz, model[2].xyz);
    const float3x3 cofactor = float3x3(cross(linear[1], linear[2]), cross(linear[2], linear[0]), cross(linear[0], linear[1]));

    VertexOutput output;
    output.position = mul(scene.views[pushConstant.viewIndex].viewProjection, mul(model, float4(input.position, 1.0)));
    output.normal = mul(cofactor, input.normal) * sign(determinant(linear));
    output.UV = input.UV;
    return output;
}

[shader("fragment")]
FragmentOutput fragmentMain(const VertexOutput input)
{
    const ObjectData object = sceneUniformBuffers[pushConstant.sceneUniformBufferID].objects[pushConstant.objectIndex];

    FragmentOutput output;
    output.albedo = float4(object.albedoColor, 1.0);
    output.normalShininess = float4(normalize(input.normal), object.shininess);
    return output;
}
