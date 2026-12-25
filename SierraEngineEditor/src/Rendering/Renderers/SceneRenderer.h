//
// Created by Nikolay Kanchevski on 25.11.26.
//

#pragma once

#include <SierraEngine/src/Rendering/Graph/RenderGraphRenderer.h>
#include <SierraEngine/src/Rendering/Objects/RenderScene.h>

#include "../Tasks/Drawing/DeferredRenderTask.h"
#include "../Tasks/Post-Processing/ToneMapTask.h"

namespace SierraEngine
{

    struct SceneRendererCreateInfo
    {
        const Sierra::Device& device;
        RenderScene& renderScene;

        // Vertex shader of the passes, which draw over the whole screen (deferred lighting, tone mapping and FXAA)
        const Sierra::Shader& fullscreenTriangleVertexShader;

        const Sierra::Shader& frustumCullShader;
        const Sierra::Shader& earlyDepthVertexShader;

        const Sierra::Shader& geometryVertexShader;
        const Sierra::Shader& geometryFragmentShader;
        const Sierra::Shader& lightingFragmentShader;

        const Sierra::Shader& toneMapFragmentShader;
        const Sierra::Shader& fxaaFragmentShader;
    };

    struct SceneRendererRenderInfo
    {
        const Camera& camera;
        const Transform& eye;
    };

    class SceneRenderer final : public RenderGraphRenderer
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit SceneRenderer(const SceneRendererCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void Render(const CommandFrame& commandFrame, RenderTargetID renderTarget, const SceneRendererRenderInfo& renderInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] const Sierra::Image* GetRenderTargetEntityIDs(RenderTargetID ID) const;

    private:
        RenderScene& renderScene;

        void Render(const CommandFrame& commandFrame, RenderTargetID renderTarget) override;

    };

}
