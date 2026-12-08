//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include "SierraEngine.slang"

#include "../../Common/DrawScene.slang"

static const float DEFAULT_SPECULAR_STRENGTH = 0.5;

struct PushConstant
{
    uint sceneStorageBufferID;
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
    [[vk::location(0)]] float3 normal;
    [[vk::location(1)]] float2 UV;
};

struct FragmentOutput
{
    uint entityIDs : SV_Target0;
    float4 albedo : SV_Target1;
    float4 normalShininess : SV_Target2;
};

[shader("vertex")]
VertexOutput vertexMain(const VertexInput input)
{
    const StructuredBuffer<SceneStorageBuffer> sceneBuffer = sceneStorageBuffers[pushConstant.sceneStorageBufferID];
    const float4x4 model = sceneBuffer[0].meshes[pushConstant.meshIndex].model;

    VertexOutput output;
    output.position = GetWorldPosition(input.position, model, sceneBuffer[0].views[pushConstant.viewIndex].viewProjection);
    output.normal = GetWorldNormal(input.normal, model);
    output.UV = input.UV;
    return output;
}

[shader("fragment")]
FragmentOutput fragmentMain(const VertexOutput input)
{
    const StructuredBuffer<SceneStorageBuffer> sceneBuffer = sceneStorageBuffers[pushConstant.sceneStorageBufferID];
    const MaterialData material = sceneBuffer[0].materials[sceneBuffer[0].meshes[pushConstant.meshIndex].materialIndex];

    // Texture, if material has one, is tinted by material's color
    float3 albedo = material.albedoTint;
    if (material.albedoImageID != NO_MATERIAL_IMAGE_ID)
    {
        albedo *= Sierra::GetSampledImage2D(material.albedoImageID).Sample(Sierra::GetSampler(material.samplerID), input.UV).rgb;
    }

    // TODO: Replace with PBR metallic-roughness; strength is read from R, as specular maps are usually grayscale
    float specularStrength = DEFAULT_SPECULAR_STRENGTH;
    if (material.specularImageID != NO_MATERIAL_IMAGE_ID)
    {
        specularStrength = Sierra::GetSampledImage2D(material.specularImageID).Sample(Sierra::GetSampler(material.samplerID), input.UV).r;
    }

    FragmentOutput output;
    output.entityIDs = sceneBuffer[0].meshes[pushConstant.meshIndex].ID;
    output.albedo = float4(albedo, specularStrength);
    output.normalShininess = float4(normalize(input.normal), material.shininess);
    return output;
}
