//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include <SierraEngine/SierraEngine.slang>

#include "DeferredRender.slang"

constexpr f32 DEFAULT_SPECULAR_STRENGTH = 0.5;

struct VertexInput
{
    f32x3 position;
    f32x3 normal;
    f32x2 UV;
};

struct VertexOutput
{
    f32x4 position : SV_Position;
    f32x3 normal;
    f32x2 UV;
};

struct FragmentOutput
{
    u32 entityIDs : SV_Target0;
    f32x4 albedo : SV_Target1;
    f32x4 normalShininess : SV_Target2;
};

[shader("vertex")]
VertexOutput vertexMain(const VertexInput input, uniform GeometryPushConstant pushConstant)
{
    const SceneData scene = pushConstant.scene.ReadAs<SceneData>();
    const f32x4x4 model = scene.meshes.ReadAs<MeshData>(pushConstant.meshIndex).model;

    VertexOutput output;
    output.position = GetWorldPosition(input.position, model, scene.views[pushConstant.viewIndex].viewProjection);
    output.normal = GetWorldNormal(input.normal, model);
    output.UV = input.UV;
    return output;
}

[shader("fragment")]
FragmentOutput fragmentMain(const VertexOutput input, uniform GeometryPushConstant pushConstant)
{
    const SceneData scene = pushConstant.scene.ReadAs<SceneData>();
    const MeshData mesh = scene.meshes.ReadAs<MeshData>(pushConstant.meshIndex);

    MaterialData material = scene.defaultMaterial;
    if (mesh.materialIndex != DEFAULT_MATERIAL_INDEX)
    {
        material = scene.materials.ReadAs<MaterialData>(mesh.materialIndex);
    }

    // Texture, if material has one, is tinted by material's color
    f32x3 albedo = material.albedoTint;
    if (material.albedoImage != Sierra::NULL_IMAGE_2D)
    {
        albedo *= material.sampler.Sample(material.albedoImage, input.UV).rgb;
    }

    // TODO: Replace with PBR metallic-roughness; strength is read from R, as specular maps are usually grayscale
    f32 specularStrength = DEFAULT_SPECULAR_STRENGTH;
    if (material.specularImage != Sierra::NULL_IMAGE_2D)
    {
        specularStrength = material.sampler.Sample(material.specularImage, input.UV).r;
    }

    FragmentOutput output;
    output.entityIDs = mesh.ID;
    output.albedo = f32x4(albedo, specularStrength);
    output.normalShininess = f32x4(normalize(input.normal), material.shininess);
    return output;
}
