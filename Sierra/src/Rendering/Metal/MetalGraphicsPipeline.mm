//
// Created by Nikolay Kanchevski on 01.01.24.
//

#include "MetalGraphicsPipeline.h"

#include "MetalShader.h"
#include "MetalRenderPass.h"
#include "MetalImage.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    MTLCullMode CullModeToCullMode(const CullMode cullMode)
    {
        switch (cullMode)
        {
            case CullMode::None:        return MTLCullModeNone;
            case CullMode::Front:       return MTLCullModeFront;
            case CullMode::Back:        return MTLCullModeBack;
        }

        std::unreachable();
    }

    MTLTriangleFillMode ShadeModeToTriangleFillMode(const ShadeMode shadeMode)
    {
        switch (shadeMode)
        {
            case ShadeMode::Fill:           return MTLTriangleFillModeFill;
            case ShadeMode::Wireframe:      return MTLTriangleFillModeLines;
        }

        std::unreachable();
    }

    MTLWinding FrontFaceModeToWinding(const FrontFaceMode frontFaceMode)
    {
        switch (frontFaceMode)
        {
            case FrontFaceMode::Clockwise:              return MTLWindingClockwise;
            case FrontFaceMode::CounterClockwise:       return MTLWindingCounterClockwise;
        }

        std::unreachable();
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalDevice::CreateGraphicsPipeline(const GraphicsPipelineCreateInfo& createInfo, std::unique_ptr<GraphicsPipeline>& outGraphicsPipeline) const
    {
        if (const DeviceResult result = Device::CreateGraphicsPipeline(createInfo, outGraphicsPipeline); result != DeviceResult::Success)
            return result;

        ShadeMode shadeMode = createInfo.preferredShadeMode;
        if (shadeMode == ShadeMode::Wireframe && !IsFeatureEnabled(DeviceFeatures::WireframeShading))
        {
            SR_WARNING("Cannot create Graphics Pipeline [{0}] using [ShadeMode::Wireframe], as device [{1}] does not have [DeviceFeatures::WireframeShading] enabled", createInfo.name, GetName());
            shadeMode = ShadeMode::Fill;
        }

        std::unique_ptr<MetalGraphicsPipeline> graphicsPipeline(new MetalGraphicsPipeline());
        graphicsPipeline->name = createInfo.name;
        graphicsPipeline->cullMode = CullModeToCullMode(createInfo.cullMode);
        graphicsPipeline->triangleFillMode = ShadeModeToTriangleFillMode(shadeMode);
        graphicsPipeline->winding = FrontFaceModeToWinding(createInfo.frontFaceMode);

        const MetalShader& metalVertexShader = static_cast<const MetalShader&>(createInfo.vertexShader);

        const MetalRenderPass& metalRenderPass = static_cast<const MetalRenderPass&>(createInfo.templateRenderPass);

        // Allocate pipeline descriptor
        MTLRenderPipelineDescriptor* const renderPipelineDescriptor = [[MTLRenderPipelineDescriptor alloc] init];
        SetResourceName(renderPipelineDescriptor, createInfo.name);

        // Configure pipeline descriptor's shaders
        [renderPipelineDescriptor setVertexFunction: metalVertexShader.GetEntryFunction()];
        if (createInfo.fragmentShader != nullptr)
        {
            const MetalShader& metalFragmentShader = static_cast<const MetalShader&>(*createInfo.fragmentShader);

            [renderPipelineDescriptor setFragmentFunction: metalFragmentShader.GetEntryFunction()];
            graphicsPipeline->hasFragmentShader = true;
        }

        // Set sample count
        [renderPipelineDescriptor setRasterSampleCount: ImageSamplingToUInteger(createInfo.sampling)];

        // Configure blending & pixel formats
        for (NSUInteger i = 0; i < metalRenderPass.GetSubpassColorAttachmentCount(createInfo.subpassIndex); i++)
        {
            const MTLRenderPipelineColorAttachmentDescriptor* const colorAttachment = [renderPipelineDescriptor.colorAttachments objectAtIndexedSubscript: i];
            [colorAttachment setPixelFormat: ImageFormatToPixelFormat(metalRenderPass.GetSubpassColorAttachmentFormat(createInfo.subpassIndex, i))];
            [colorAttachment setBlendingEnabled:createInfo.blendMode != BlendMode::None];
            [colorAttachment setRgbBlendOperation: MTLBlendOperationAdd];
            [colorAttachment setSourceRGBBlendFactor: MTLBlendFactorSourceAlpha];
            [colorAttachment setDestinationRGBBlendFactor: MTLBlendFactorOneMinusSourceAlpha];
            [colorAttachment setAlphaBlendOperation: MTLBlendOperationAdd];
            [colorAttachment setSourceAlphaBlendFactor: MTLBlendFactorOne];
            [colorAttachment setDestinationAlphaBlendFactor: MTLBlendFactorOneMinusSourceAlpha];
        }

        // Depth state must follow the pipeline's subpass, as subpasses which only read the depth attachment as an input have no depth texture bound in their Metal render pass
        const bool subpassHasDepthAttachment = metalRenderPass.GetSubpassDepthAttachmentFormat(createInfo.subpassIndex) != ImageFormat::Undefined;
        if (subpassHasDepthAttachment)
        {
            [renderPipelineDescriptor setDepthAttachmentPixelFormat: ImageFormatToPixelFormat(metalRenderPass.GetSubpassDepthAttachmentFormat(createInfo.subpassIndex))];
        }

        // Set up vertex attributes
        MTLVertexDescriptor* const vertexDescriptor = [MTLVertexDescriptor vertexDescriptor];

        u32 vertexStride = 0;
        for (size i = 0; i < createInfo.vertexInputs.size(); i++)
        {
            [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setBufferIndex: MetalResourceTable::VERTEX_BUFFER_INDEX];
            [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setOffset: vertexStride];
            switch (createInfo.vertexInputs[i])
            {
                case VertexInput::Int8:          { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatChar];             vertexStride += 1 * 1; break; }
                case VertexInput::UInt8:         { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUChar];            vertexStride += 1 * 1; break; }
                case VertexInput::Norm8:         { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatCharNormalized];   vertexStride += 1 * 1; break; }
                case VertexInput::UNorm8:        { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUCharNormalized];  vertexStride += 1 * 1; break; }
                case VertexInput::Int16:         { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatShort];            vertexStride += 1 * 2; break; }
                case VertexInput::UInt16:        { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUShort];           vertexStride += 1 * 2; break; }
                case VertexInput::Norm16:        { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatShortNormalized];  vertexStride += 1 * 2; break; }
                case VertexInput::UNorm16:       { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUShortNormalized]; vertexStride += 1 * 2; break; }
                case VertexInput::Float16:       { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatHalf];             vertexStride += 1 * 2; break; }
                case VertexInput::Int32:         { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatInt];              vertexStride += 1 * 4; break; }
                case VertexInput::UInt32:        { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUInt];             vertexStride += 1 * 4; break; }
                case VertexInput::Float32:       { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatFloat];            vertexStride += 1 * 4; break; }

                case VertexInput::Int8_2D:       { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatChar2];             vertexStride += 2 * 1; break; }
                case VertexInput::UInt8_2D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUChar2];            vertexStride += 2 * 1; break; }
                case VertexInput::Norm8_2D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatChar2Normalized];   vertexStride += 2 * 1; break; }
                case VertexInput::UNorm8_2D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUChar2Normalized];  vertexStride += 2 * 1; break; }
                case VertexInput::Int16_2D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatShort2];            vertexStride += 2 * 2; break; }
                case VertexInput::UInt16_2D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUShort2];           vertexStride += 2 * 2; break; }
                case VertexInput::Norm16_2D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatShort2Normalized];  vertexStride += 2 * 2; break; }
                case VertexInput::UNorm16_2D:    { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUShort2Normalized]; vertexStride += 2 * 2; break; }
                case VertexInput::Float16_2D:    { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatHalf2];             vertexStride += 2 * 2; break; }
                case VertexInput::Int32_2D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatInt2];              vertexStride += 2 * 4; break; }
                case VertexInput::UInt32_2D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUInt2];             vertexStride += 2 * 4; break; }
                case VertexInput::Float32_2D:    { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatFloat2];            vertexStride += 2 * 4; break; }

                case VertexInput::Int8_3D:       { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatChar3];             vertexStride += 3 * 1; break; }
                case VertexInput::UInt8_3D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUChar3];            vertexStride += 3 * 1; break; }
                case VertexInput::Norm8_3D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatChar3Normalized];   vertexStride += 3 * 1; break; }
                case VertexInput::UNorm8_3D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUChar3Normalized];  vertexStride += 3 * 1; break; }
                case VertexInput::Int16_3D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatShort3];            vertexStride += 3 * 2; break; }
                case VertexInput::UInt16_3D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUShort3];           vertexStride += 3 * 2; break; }
                case VertexInput::Norm16_3D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatShort3Normalized];  vertexStride += 3 * 2; break; }
                case VertexInput::UNorm16_3D:    { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUShort3Normalized]; vertexStride += 3 * 2; break; }
                case VertexInput::Float16_3D:    { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatHalf3];             vertexStride += 3 * 2; break; }
                case VertexInput::Int32_3D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatInt3];              vertexStride += 3 * 4; break; }
                case VertexInput::UInt32_3D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUInt3];             vertexStride += 3 * 4; break; }
                case VertexInput::Float32_3D:    { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatFloat3];            vertexStride += 3 * 4; break; }

                case VertexInput::Int8_4D:       { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatChar4];             vertexStride += 4 * 1; break; }
                case VertexInput::UInt8_4D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUChar4];            vertexStride += 4 * 1; break; }
                case VertexInput::Norm8_4D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatChar4Normalized];   vertexStride += 4 * 1; break; }
                case VertexInput::UNorm8_4D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUChar4Normalized];  vertexStride += 4 * 1; break; }
                case VertexInput::Int16_4D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatShort4];            vertexStride += 4 * 2; break; }
                case VertexInput::UInt16_4D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUShort4];           vertexStride += 4 * 2; break; }
                case VertexInput::Norm16_4D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatShort4Normalized];  vertexStride += 4 * 2; break; }
                case VertexInput::UNorm16_4D:    { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUShort4Normalized]; vertexStride += 4 * 2; break; }
                case VertexInput::Float16_4D:    { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatHalf4];             vertexStride += 4 * 2; break; }
                case VertexInput::Int32_4D:      { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatInt4];              vertexStride += 4 * 4; break; }
                case VertexInput::UInt32_4D:     { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatUInt4];             vertexStride += 4 * 4; break; }
                case VertexInput::Float32_4D:    { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatFloat4];            vertexStride += 4 * 4; break; }
            }
        }

        for (const VertexInput vertexInput : createInfo.vertexInputPadding)
        {
            vertexStride += VertexInputToMemorySize(vertexInput);
        }
        [[vertexDescriptor.layouts objectAtIndexedSubscript: MetalResourceTable::VERTEX_BUFFER_INDEX] setStride: vertexStride];
        [renderPipelineDescriptor setVertexDescriptor: vertexDescriptor];

        // Set depth testing
        if (subpassHasDepthAttachment)
        {
            MTLDepthStencilDescriptor* const depthStencilDescriptor = [[MTLDepthStencilDescriptor alloc] init];
            SetResourceName(depthStencilDescriptor, SR_FORMAT("Depth stencil state of graphics pipeline [{0}]", createInfo.name));
            [depthStencilDescriptor setDepthWriteEnabled: metalRenderPass.SubpassWritesDepthAttachment(createInfo.subpassIndex)];
            [depthStencilDescriptor setDepthCompareFunction: MTLCompareFunctionLessEqual];

            graphicsPipeline->depthStencilState = [GetMetalDevice() newDepthStencilStateWithDescriptor: depthStencilDescriptor];
            [depthStencilDescriptor release];
        }

        // Mark vertex and bindless buffers as immutable
        [[[renderPipelineDescriptor vertexBuffers] objectAtIndexedSubscript: MetalResourceTable::VERTEX_BUFFER_INDEX] setMutability: MTLMutabilityImmutable];
        [[[renderPipelineDescriptor vertexBuffers] objectAtIndexedSubscript: MetalResourceTable::PUSH_CONSTANT_INDEX] setMutability: MTLMutabilityImmutable];
        [[[renderPipelineDescriptor vertexBuffers] objectAtIndexedSubscript: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_INDEX] setMutability: MTLMutabilityImmutable];
        [[[renderPipelineDescriptor fragmentBuffers] objectAtIndexedSubscript: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_INDEX] setMutability: MTLMutabilityImmutable];

        // Create pipeline
        NSError* error = nil;
        graphicsPipeline->renderPipelineState = [GetMetalDevice() newRenderPipelineStateWithDescriptor: renderPipelineDescriptor error: &error];
        [renderPipelineDescriptor release];

        if (error != nil)
        {
            SR_ERROR("Could not create graphics pipeline [{0}]", createInfo.name);
            return DeviceResult::Unknown;
        }

        graphicsPipeline->vertexStride = vertexStride;
        outGraphicsPipeline = std::move(graphicsPipeline);
        return DeviceResult::Success;
    }
    
    /* --- GETTER METHODS --- */

    std::string_view MetalGraphicsPipeline::GetName() const
    {
        return { [renderPipelineState.label UTF8String], [renderPipelineState.label length] };
    }

    /* --- DESTRUCTOR --- */

    MetalGraphicsPipeline::~MetalGraphicsPipeline()
    {
        [renderPipelineState release];
        if (depthStencilState != nil) [depthStencilState release];
    }

}