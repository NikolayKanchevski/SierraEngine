//
// Created by Nikolay Kanchevski on 03.12.26.
//

#include "SierraEngine.slang"

#include "../../src/Rendering/Shaders/DrawScene.slang"

static const f32x3 SKY_COLOR = f32x3(0.30, 0.45, 0.70);
static const f32 PI = 3.14159265;

struct PushConstant
{
    u32 sceneStorageBufferID;
    u32 viewIndex;

    f32x3 ambientColor;
};
SIERRA_PUSH_CONSTANT(PushConstant);

SIERRA_INPUT_ATTACHMENT(f32x4, depthInput, 0);
SIERRA_INPUT_ATTACHMENT(f32x4, albedoInput, 1);
SIERRA_INPUT_ATTACHMENT(f32x4, normalShininessInput, 2);

f32x3 GetBlinnPhong(const f32x3 normal, const f32x3 viewDirection, const f32x3 lightDirection, const f32x3 radiance, const f32x3 albedo, const f32 specularStrength, const f32 shininess)
{
    const f32 lambert = dot(normal, lightDirection);
    if (lambert <= 0.0) return f32x3(0.0);

    const f32x3 halfway = normalize(lightDirection + viewDirection);
    const f32 specular = specularStrength * pow(max(dot(normal, halfway), 0.0), shininess);
    return (albedo * lambert + specular) * radiance;
}

// Inverse-square falloff, windowed so that it reaches zero exactly at the radius
f32 GetAttenuation(const f32 distance, const f32 radius)
{
    const f32 window = saturate(1.0 - pow(distance / radius, 4.0));
    return window * window / (distance * distance + 1.0);
}

// Equirectangular images wrap 360 degrees around the Y axis from left to right, with forward (+Z) in the middle, and span from straight up to straight down from top to bottom
f32x2 GetEquirectangularUV(const f32x3 direction)
{
    // Right of forward is -X, so negating it keeps image from being mirrored
    return f32x2(atan2(-direction.x, direction.z) * (0.5 / PI) + 0.5, acos(clamp(direction.y, -1.0, 1.0)) / PI);
}

f32x3 GetSkyColor(const u32 skyboxImageID, const u32 skyboxSamplerID, const f32x3 direction)
{
    if (skyboxImageID == NO_SKYBOX_IMAGE_ID) return SKY_COLOR;

    const Texture2D skybox = Sierra::GetSampledImage2D(skyboxImageID);
    u32x2 dimensions;
    skybox.GetDimensions(dimensions.x, dimensions.y);

    // Keep rows half a texel away from the poles, as sampler wraps vertically too, which would blend top and bottom rows together
    f32x2 uv = GetEquirectangularUV(direction);
    uv.y = clamp(uv.y, 0.5 / dimensions.y, 1.0 - 0.5 / dimensions.y);

    return skybox.SampleLevel(Sierra::GetSampler(skyboxSamplerID), uv, 0).rgb;
}

// Viewports are flipped, so clip-space Y points up, while pixel rows go down
f32x2 GetClipPositionFromPosition(const f32x4 position, const f32x2 texelSize)
{
    const f32x2 uv = position.xy * texelSize;
    return f32x2(uv.x, 1.0 - uv.y) * 2.0 - 1.0;
}

[shader("fragment")]
f32x4 fragmentMain(const f32x4 fragmentPosition : SV_Position) : SV_Target
{
    const StructuredBuffer<SceneStorageBuffer> sceneBuffer = sceneStorageBuffers[pushConstant.sceneStorageBufferID];
    const ViewData view = sceneBuffer[0].views[pushConstant.viewIndex];

    const f32x4 albedoSpecular = albedoInput.SubpassLoad();
    const f32x3 albedo = albedoSpecular.rgb;
    const f32 specularStrength = albedoSpecular.a;
    const f32x4 normalShininess = normalShininessInput.SubpassLoad();
    const f32 depth = depthInput.SubpassLoad().r;
    const bool sky = depth >= 1.0;

    const f32x4 homogeneousPosition = mul(view.inverseViewProjection, f32x4(GetClipPositionFromPosition(fragmentPosition, f32x2(view.texelWidth, view.texelHeight)), depth, 1.0));
    const f32x3 position = homogeneousPosition.xyz / homogeneousPosition.w;

    // Debug views write display-ready colors, which tone mapping leaves as they are
    #if defined(DEBUG_ALBEDO)
        return f32x4(GetSRGB(albedo), 1.0);
    #elif defined(DEBUG_NORMAL)
        return f32x4(normalShininess.xyz * 0.5 + 0.5, 1.0);
    #elif defined(DEBUG_SPECULAR)
        return f32x4(f32x3(specularStrength), 1.0);
    #elif defined(DEBUG_DEPTH)
        if (sky) return f32x4(1.0);
        return f32x4(f32x3(1.0 - exp(-0.1 * distance(position, view.position))), 1.0);
    #elif defined(DEBUG_POSITION)
        if (sky) return f32x4(1.0);
        return f32x4(frac(position), 1.0);
    #endif

    // Sky pixels sit on the far plane, so direction from eye to them is the direction to look up skybox with
    f32x3 color = f32x3(0.0);
    if (sky)
    {
        color = GetSkyColor(sceneBuffer[0].skyboxImageID, sceneBuffer[0].skyboxSamplerID, normalize(position - view.position));
    }
    else
    {
        const f32x3 normal = normalize(normalShininess.xyz);
        const f32 shininess = normalShininess.w;
        const f32x3 viewDirection = normalize(view.position - position);

        color = albedo * pushConstant.ambientColor;

        for (u32 i = 0; i < sceneBuffer[0].directionalLightCount; i++)
        {
            const DirectionalLightData directionalLight = sceneBuffer[0].directionalLights[i];
            color += GetBlinnPhong(normal, viewDirection, -directionalLight.direction, directionalLight.color * directionalLight.intensity, albedo, specularStrength, shininess);
        }

        for (u32 i = 0; i < sceneBuffer[0].pointLightCount; i++)
        {
            const PointLightData pointLight = sceneBuffer[0].pointLights[i];
            const f32x3 toLight = pointLight.position - position;
            const f32 lightDistance = length(toLight);
            if (lightDistance >= pointLight.radius) continue;

            const f32x3 radiance = pointLight.color * pointLight.intensity * GetAttenuation(lightDistance, pointLight.radius);
            color += GetBlinnPhong(normal, viewDirection, toLight / lightDistance, radiance, albedo, specularStrength, shininess);
        }
    }

    return f32x4(color, 1.0);
}
