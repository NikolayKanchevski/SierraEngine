//
// Created by Nikolay Kanchevski on 01.01.24.
//

#pragma once

#if !defined(__OBJC__)
    namespace Sierra
    {
        using MTLRenderPipelineState = void;
        using MTLDepthStencilState = void;

        using MTLCullMode = unsigned long;
        using MTLTriangleFillMode = unsigned long;
        using MTLWinding = unsigned long;
    }
#endif

#include "MetalResource.h"
#include "../GraphicsPipeline.h"

#include "MetalDevice.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */
    [[nodiscard]] SIERRA_API MTLCullMode CullModeToCullMode(CullMode cullMode);
    [[nodiscard]] SIERRA_API MTLTriangleFillMode ShadeModeToTriangleFillMode(ShadeMode shadeMode);
    [[nodiscard]] SIERRA_API MTLWinding FrontFaceModeToWinding(FrontFaceMode frontFaceMode);

    class SIERRA_API MetalGraphicsPipeline final : public GraphicsPipeline, public MetalResource
    {
    public:
        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const override;

        [[nodiscard]] id<MTLRenderPipelineState> GetRenderPipelineState() const { return renderPipelineState; }
        [[nodiscard]] id<MTLDepthStencilState> GetDepthStencilState() const { return depthStencilState; }

        [[nodiscard]] u32 GetVertexStride() const { return vertexStride; }
        [[nodiscard]] bool HasFragmentShader() const { return hasFragmentShader; }

        [[nodiscard]] MTLCullMode GetCullMode() const { return cullMode; }
        [[nodiscard]] MTLTriangleFillMode GetTriangleFillMode() const { return triangleFillMode; }
        [[nodiscard]] MTLWinding GetWinding() const { return winding; }

        /* --- DESTRUCTOR --- */
        ~MetalGraphicsPipeline() override;

    private:
        friend class MetalDevice;

        /* --- CONSTRUCTORS --- */
        MetalGraphicsPipeline() = default;

        /* --- PROPERTIES --- */
        MTLCullMode cullMode = MTLCullModeNone;
        MTLTriangleFillMode triangleFillMode = MTLTriangleFillModeFill;
        MTLWinding winding = MTLWindingCounterClockwise;

        id<MTLRenderPipelineState> renderPipelineState = nil;
        id<MTLDepthStencilState> depthStencilState = nil;

        u32 vertexStride = 0;
        bool hasFragmentShader = false;

    };

}
