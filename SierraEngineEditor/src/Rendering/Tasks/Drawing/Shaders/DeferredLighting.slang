//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include "SierraEngine.slang"

#include "../../Common/DrawScene.slang"

static const float3 SKY_COLOR = float3(0.30, 0.45, 0.70);
static const float PI = 3.14159265;

struct PushConstant
{
    uint sceneStorageBufferID;
    uint viewIndex;

    float3 ambientColor;
};
SIERRA_PUSH_CONSTANT(PushConstant, pushConstant);

SIERRA_INPUT_ATTACHMENT(float4, depthInput, 0);
SIERRA_INPUT_ATTACHMENT(float4, albedoInput, 1);
SIERRA_INPUT_ATTACHMENT(float4, normalShininessInput, 2);

float3 GetBlinnPhong(const float3 normal, const float3 viewDirection, const float3 lightDirection, const float3 radiance, const float3 albedo, const float specularStrength, const float shininess)
{
    const float lambert = dot(normal, lightDirection);
    if (lambert <= 0.0) return float3(0.0);

    const float3 halfway = normalize(lightDirection + viewDirection);
    const float specular = specularStrength * pow(max(dot(normal, halfway), 0.0), shininess);
    return (albedo * lambert + specular) * radiance;
}

// Inverse-square falloff, windowed so that it reaches zero exactly at the radius
float GetAttenuation(const float distance, const float radius)
{
    const float window = saturate(1.0 - pow(distance / radius, 4.0));
    return window * window / (distance * distance + 1.0);
}

// Equirectangular images wrap 360 degrees around the Y axis from left to right, with forward (+Z) in the middle, and span from straight up to straight down from top to bottom
float2 GetEquirectangularUV(const float3 direction)
{
    // Right of forward is -X, so negating it keeps image from being mirrored
    return float2(atan2(-direction.x, direction.z) * (0.5 / PI) + 0.5, acos(clamp(direction.y, -1.0, 1.0)) / PI);
}

float3 GetSkyColor(const uint skyboxImageID, const uint skyboxSamplerID, const float3 direction)
{
    if (skyboxImageID == NO_SKYBOX_IMAGE_ID) return SKY_COLOR;

    const Texture2D skybox = Sierra::GetSampledImage2D(skyboxImageID);
    uint2 dimensions;
    skybox.GetDimensions(dimensions.x, dimensions.y);

    // Keep rows half a texel away from the poles, as sampler wraps vertically too, which would blend top and bottom rows together
    float2 uv = GetEquirectangularUV(direction);
    uv.y = clamp(uv.y, 0.5 / dimensions.y, 1.0 - 0.5 / dimensions.y);

    return skybox.SampleLevel(Sierra::GetSampler(skyboxSamplerID), uv, 0).rgb;
}

// Viewports are flipped, so clip-space Y points up, while pixel rows go down
float2 GetClipPositionFromPosition(const float4 position, const float2 texelSize)
{
    const float2 uv = position.xy * texelSize;
    return float2(uv.x, 1.0 - uv.y) * 2.0 - 1.0;
}

[shader("fragment")]
float4 fragmentMain(const float4 fragmentPosition : SV_Position) : SV_Target
{
    const StructuredBuffer<SceneStorageBuffer> sceneBuffer = sceneStorageBuffers[pushConstant.sceneStorageBufferID];
    const ViewData view = sceneBuffer[0].views[pushConstant.viewIndex];

    const float4 albedoSpecular = albedoInput.SubpassLoad();
    const float3 albedo = albedoSpecular.rgb;
    const float specularStrength = albedoSpecular.a;
    const float4 normalShininess = normalShininessInput.SubpassLoad();
    const float depth = depthInput.SubpassLoad().r;
    const bool sky = depth >= 1.0;

    const float4 homogeneousPosition = mul(view.inverseViewProjection, float4(GetClipPositionFromPosition(fragmentPosition, float2(view.texelWidth, view.texelHeight)), depth, 1.0));
    const float3 position = homogeneousPosition.xyz / homogeneousPosition.w;

    // Debug views write display-ready colors, which tone mapping leaves as they are
    #if defined(DEBUG_ALBEDO)
        return float4(GetSRGB(albedo), 1.0);
    #elif defined(DEBUG_NORMAL)
        return float4(normalShininess.xyz * 0.5 + 0.5, 1.0);
    #elif defined(DEBUG_SPECULAR)
        return float4(float3(specularStrength), 1.0);
    #elif defined(DEBUG_DEPTH)
        if (sky) return float4(1.0);
        return float4(float3(1.0 - exp(-0.1 * distance(position, view.position))), 1.0);
    #elif defined(DEBUG_POSITION)
        if (sky) return float4(1.0);
        return float4(frac(position), 1.0);
    #endif

    // Sky pixels sit on the far plane, so direction from eye to them is the direction to look up skybox with
    float3 color = float3(0.0);
    if (sky)
    {
        color = GetSkyColor(sceneBuffer[0].skyboxImageID, sceneBuffer[0].skyboxSamplerID, normalize(position - view.position));
    }
    else
    {
        const float3 normal = normalize(normalShininess.xyz);
        const float shininess = normalShininess.w;
        const float3 viewDirection = normalize(view.position - position);

        color = albedo * pushConstant.ambientColor;

        for (uint i = 0; i < sceneBuffer[0].directionalLightCount; i++)
        {
            const DirectionalLightData directionalLight = sceneBuffer[0].directionalLights[i];
            color += GetBlinnPhong(normal, viewDirection, -directionalLight.direction, directionalLight.color * directionalLight.intensity, albedo, specularStrength, shininess);
        }

        for (uint i = 0; i < sceneBuffer[0].pointLightCount; i++)
        {
            const PointLightData pointLight = sceneBuffer[0].pointLights[i];
            const float3 toLight = pointLight.position - position;
            const float lightDistance = length(toLight);
            if (lightDistance >= pointLight.radius) continue;

            const float3 radiance = pointLight.color * pointLight.intensity * GetAttenuation(lightDistance, pointLight.radius);
            color += GetBlinnPhong(normal, viewDirection, toLight / lightDistance, radiance, albedo, specularStrength, shininess);
        }
    }

    return float4(color, 1.0);
}
