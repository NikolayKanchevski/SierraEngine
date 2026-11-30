#include "DeferredCommon.slang"

// Must match RenderDebugView
static const uint32 DEBUG_VIEW_NONE = 0;
static const uint32 DEBUG_VIEW_ALBEDO = 1;
static const uint32 DEBUG_VIEW_NORMAL = 2;
static const uint32 DEBUG_VIEW_DEPTH = 3;
static const uint32 DEBUG_VIEW_POSITION = 4;

static const float3 SKY_COLOR = float3(0.30, 0.45, 0.70);
static const float32 SPECULAR_STRENGTH = 0.5;

struct PushConstant
{
    uint32 sceneUniformBufferID;
    uint32 viewIndex;
    uint32 debugView;
    float32 exposure;
    float3 ambientColor;
};
[[vk::push_constant]] ConstantBuffer<PushConstant> pushConstant;

// Must match the order of the assembly subpass' inputs in DeferredRenderer.cpp
SIERRA_INPUT_ATTACHMENT(float4, albedoInput, 0);
SIERRA_INPUT_ATTACHMENT(float4, normalShininessInput, 1);
SIERRA_INPUT_ATTACHMENT(float4, depthInput, 2);

struct VertexOutput
{
    float4 position : SV_Position;
    [[vk::location(0)]] float2 clipPosition;
};

float3 GetBlinnPhong(const float3 normal, const float3 viewDirection, const float3 lightDirection, const float3 radiance, const float3 albedo, const float32 shininess)
{
    const float32 lambert = dot(normal, lightDirection);
    if (lambert <= 0.0) return float3(0.0);

    const float3 halfway = normalize(lightDirection + viewDirection);
    const float32 specular = SPECULAR_STRENGTH * pow(max(dot(normal, halfway), 0.0), shininess);
    return (albedo * lambert + specular) * radiance;
}

// Inverse-square falloff, windowed so that it reaches zero exactly at the radius
float32 GetAttenuation(const float32 distance, const float32 radius)
{
    const float32 window = saturate(1.0 - pow(distance / radius, 4.0));
    return window * window / (distance * distance + 1.0);
}

// Narkowicz's fit of the ACES filmic curve
float3 GetACESFilmic(const float3 color)
{
    return saturate((color * (2.51 * color + 0.03)) / (color * (2.43 * color + 0.59) + 0.14));
}

// The output image is not of an sRGB format, as the UNorm swapchain ImGui draws it to would then receive linear values
float3 GetSRGB(const float3 color)
{
    return select(color <= 0.0031308, color * 12.92, 1.055 * pow(color, 1.0 / 2.4) - 0.055);
}

[shader("vertex")]
VertexOutput vertexMain(const uint32 vertexIndex : SV_VulkanVertexID)
{
    // A single triangle covers the whole screen, so no vertex buffer is needed
    const float2 corner = float2((vertexIndex << 1) & 2, vertexIndex & 2) * 2.0 - 1.0;

    VertexOutput output;
    output.position = float4(corner, 0.0, 1.0);
    output.clipPosition = corner;
    return output;
}

[shader("fragment")]
float4 fragmentMain(const VertexOutput input) : SV_Target
{
    const ConstantBuffer<SceneUniformBuffer> scene = sceneUniformBuffers[pushConstant.sceneUniformBufferID];
    const ViewData view = scene.views[pushConstant.viewIndex];

    const float3 albedo = albedoInput.SubpassLoad().rgb;
    const float4 normalShininess = normalShininessInput.SubpassLoad();
    const float32 depth = depthInput.SubpassLoad().r;
    const bool sky = depth >= 1.0;

    const float4 homogeneousPosition = mul(view.inverseViewProjection, float4(input.clipPosition, depth, 1.0));
    const float3 position = homogeneousPosition.xyz / homogeneousPosition.w;

    switch (pushConstant.debugView)
    {
        case DEBUG_VIEW_ALBEDO:
        {
            return float4(GetSRGB(albedo), 1.0);
        }
        case DEBUG_VIEW_NORMAL:
        {
            return float4(normalShininess.xyz * 0.5 + 0.5, 1.0);
        }
        case DEBUG_VIEW_DEPTH:
        {
            if (sky) return float4(1.0);
            return float4(float3(1.0 - exp(-0.1 * distance(position, view.position))), 1.0);
        }
        case DEBUG_VIEW_POSITION:
        {
            if (sky) return float4(1.0);
            return float4(frac(position), 1.0);
        }
        default:
        {
            break;
        }
    }

    float3 color = SKY_COLOR;
    if (!sky)
    {
        const float3 normal = normalize(normalShininess.xyz);
        const float32 shininess = normalShininess.w;
        const float3 viewDirection = normalize(view.position - position);

        color = albedo * pushConstant.ambientColor;

        for (uint32 i = 0; i < scene.directionalLightCount; i++)
        {
            const DirectionalLightData directionalLight = scene.directionalLights[i];
            color += GetBlinnPhong(normal, viewDirection, -directionalLight.direction, directionalLight.color * directionalLight.intensity, albedo, shininess);
        }

        for (uint32 i = 0; i < scene.pointLightCount; i++)
        {
            const PointLightData pointLight = scene.pointLights[i];
            const float3 toLight = pointLight.position - position;
            const float32 lightDistance = length(toLight);
            if (lightDistance >= pointLight.radius) continue;

            const float3 radiance = pointLight.color * pointLight.intensity * GetAttenuation(lightDistance, pointLight.radius);
            color += GetBlinnPhong(normal, viewDirection, toLight / lightDistance, radiance, albedo, shininess);
        }
    }

    return float4(GetSRGB(GetACESFilmic(color * pushConstant.exposure)), 1.0);
}
