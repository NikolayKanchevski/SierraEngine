//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include <SierraEngine/SierraEngine.slang>

#include "DeferredRender.slang"

constexpr f32 DEFAULT_SPECULAR_STRENGTH = 0.5;
constexpr f32 DEFAULT_SHININESS = 32.0;

struct VertexInput
{
    f32x3 position;
    f32x3 normal;
    f32x2 UV;
    f32x4 tangent;

    u32 meshIndex : SV_StartInstanceLocation;
};

struct VertexOutput
{
    f32x4 position : SV_Position;
    f32x3 normal;
    f32x2 UV;
    f32x4 tangent;

    nointerpolation u32 entityID;
    nointerpolation u32 materialIndex;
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
    const MeshData mesh = scene.meshes.ReadAs<MeshData>(input.meshIndex);

    VertexOutput output;
    output.position = GetWorldPosition(input.position, mesh.model, scene.views[pushConstant.viewIndex].viewProjection);
    output.normal = GetWorldNormal(input.normal, mesh.model);
    output.UV = input.UV;
    output.tangent = GetWorldTangent(input.tangent, mesh.model);

    output.materialIndex = mesh.materialIndex;
    output.entityID = mesh.entityID;

    return output;
}

[shader("fragment")]
FragmentOutput fragmentMain(const VertexOutput input, uniform GeometryPushConstant pushConstant)
{
    const SceneData scene = pushConstant.scene.ReadAs<SceneData>();

    // NOTE: A zeroed ID is a valid slot, so the default material must name its absent images explicitly
    MaterialData material = { };
    if (input.materialIndex != DEFAULT_MATERIAL_INDEX)
    {
        material = scene.materials.ReadAs<MaterialData>(input.materialIndex);
    }

    // Texture, if material has one, is tinted by material's color
    f32x3 albedo = material.albedoTint;
    if (material.albedoImage != Sierra::NULL_IMAGE_2D)
    {
        albedo *= material.albedoSampler.Sample(material.albedoImage, input.UV).rgb;
    }

    // TODO: Replace with PBR metallic-roughness; strength is read from R, as specular maps are usually grayscale
    f32 specularStrength = DEFAULT_SPECULAR_STRENGTH;
    if (material.specularImage != Sierra::NULL_IMAGE_2D)
    {
        specularStrength = material.specularSampler.Sample(material.specularImage, input.UV).r;
    }

    // Z is rebuilt from X and Y, so two-channel normal maps (such as BC5) work too
    f32x3 normal = normalize(input.normal);
    if (material.normalImage != Sierra::NULL_IMAGE_2D)
    {
        const f32x2 tangentNormalXY = material.normalSampler.Sample(material.normalImage, input.UV).xy * 2.0 - 1.0;
        const f32x3 tangentNormal = f32x3(tangentNormalXY, sqrt(saturate(1.0 - dot(tangentNormalXY, tangentNormalXY))));

        // Interpolation leaves the tangent no longer perpendicular to the normal, and meshes without UVs have none at all
        const f32x3 tangent = input.tangent.xyz - normal * dot(normal, input.tangent.xyz);
        if (dot(tangent, tangent) > 0.0)
        {
            const f32x3 unitTangent = normalize(tangent);
            const f32x3 bitangent = cross(normal, unitTangent) * input.tangent.w;
            normal = normalize(unitTangent * tangentNormal.x + bitangent * tangentNormal.y + normal * tangentNormal.z);
        }
    }

    FragmentOutput output;
    output.entityIDs = input.entityID;
    output.albedo = f32x4(albedo, specularStrength);
    output.normalShininess = f32x4(normal, material.shininess);
    return output;
}
