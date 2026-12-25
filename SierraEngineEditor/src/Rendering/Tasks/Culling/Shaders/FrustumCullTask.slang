//
// Created by Nikolay Kanchevski on 25.12.26.
//

#include <SierraEngine/SierraEngine.slang>

#include "FrustumCull.slang"

[[NoDiscard]] bool IsSphereInFrustum(const f32x3 center, const f32 radius, const FrustumPlanes planes)
{
    for (u32 i = 0; i < 6; i++)
    {
        if (dot(planes[i].xyz, center) + planes[i].w < -radius) return false;
    }

    return true;
}

[shader("compute")]
[numthreads(FRUSTUM_CULL_THREAD_COUNT, 1, 1)]
void computeMain(const u32x3 threadID : SV_DispatchThreadID, uniform FrustumCullPushConstant pushConstant)
{
    const u32 drawIndex = threadID.x;
    if (drawIndex >= pushConstant.drawCount) return;

    Sierra::DrawIndexedIndirectCommandData draw = pushConstant.inputDraws.ReadAs<Sierra::DrawIndexedIndirectCommandData>(drawIndex);

    const SceneData scene = pushConstant.scene.ReadAs<SceneData>();
    const MeshData mesh = scene.meshes.ReadAs<MeshData>(draw.firstInstance);

    // Scaling stretches the sphere along each axis by a different amount, so its radius grows by the largest of them to keep enclosing the mesh
    const f32x3 center = mul(mesh.model, f32x4(mesh.bounds.center, 1.0)).xyz;
    const f32x3 axisX = mul(mesh.model, f32x4(1.0, 0.0, 0.0, 0.0)).xyz;
    const f32x3 axisY = mul(mesh.model, f32x4(0.0, 1.0, 0.0, 0.0)).xyz;
    const f32x3 axisZ = mul(mesh.model, f32x4(0.0, 0.0, 1.0, 0.0)).xyz;
    const f32 scale = sqrt(max(max(dot(axisX, axisX), dot(axisY, axisY)), dot(axisZ, axisZ)));

    // Culled draws stay in place with no instances, so the output keeps the input's layout and is drawn with the same count
    if (!IsSphereInFrustum(center, mesh.bounds.radius * scale, scene.views[pushConstant.viewIndex].frustumPlanes)) draw.instanceCount = 0;
    pushConstant.outputDraws.WriteAs<Sierra::DrawIndexedIndirectCommandData>(drawIndex, draw);
}
