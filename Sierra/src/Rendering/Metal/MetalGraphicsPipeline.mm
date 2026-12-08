//
// Created by Nikolay Kanchevski on 01.01.24.
//

#include "MetalGraphicsPipeline.h"

#include "MetalShader.h"
#include "MetalRenderPass.h"
#include "MetalImage.h"

#include "../DeviceErrors.h"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    MTLCullMode CullModeToCullMode(const CullMode cullMode) noexcept
    {
        switch (cullMode)
        {
            case CullMode::None:        return MTLCullModeNone;
            case CullMode::Front:       return MTLCullModeFront;
            case CullMode::Back:        return MTLCullModeBack;
        }

        return MTLCullModeNone;
    }

    MTLTriangleFillMode ShadeModeToTriangleFillMode(const ShadeMode shadeMode) noexcept
    {
        switch (shadeMode)
        {
            case ShadeMode::Fill:           return MTLTriangleFillModeFill;
            case ShadeMode::Wireframe:      return MTLTriangleFillModeLines;
        }

        return MTLTriangleFillModeFill;
    }

    MTLWinding FrontFaceModeToWinding(const FrontFaceMode frontFaceMode) noexcept
    {
        switch (frontFaceMode)
        {
            case FrontFaceMode::Clockwise:              return MTLWindingClockwise;
            case FrontFaceMode::CounterClockwise:       return MTLWindingCounterClockwise;
        }

        return MTLWindingClockwise;
    }

    /* --- CONSTRUCTORS --- */

    MetalGraphicsPipeline::MetalGraphicsPipeline(const MetalDevice& device, const GraphicsPipelineCreateInfo& createInfo)
        : GraphicsPipeline(createInfo), MetalResource(createInfo.name), cullMode(CullModeToCullMode(createInfo.cullMode)), triangleFillMode(ShadeModeToTriangleFillMode(createInfo.shadeMode)), winding(FrontFaceModeToWinding(createInfo.frontFaceMode))
    {
        SR_THROW_IF(createInfo.vertexShader.GetBackendType() != RenderingBackendType::Metal, UnexpectedTypeError(SR_FORMAT("Cannot create graphics pipeline [{0}] with vertex shader [{1}], as its backend type differs from [RenderingBackendType::Metal]", createInfo.name, createInfo.vertexShader.GetName())));
        const MetalShader& metalVertexShader = static_cast<const MetalShader&>(createInfo.vertexShader);

        SR_THROW_IF(createInfo.templateRenderPass.GetBackendType() != RenderingBackendType::Metal, UnexpectedTypeError(SR_FORMAT("Cannot create graphics pipeline [{0}] with template render pass [{1}], as its backend type differs from [RenderingBackendType::Metal]", createInfo.name, createInfo.templateRenderPass.GetName())));
        const MetalRenderPass& metalRenderPass = static_cast<const MetalRenderPass&>(createInfo.templateRenderPass);

        // Allocate pipeline descriptor
        MTLRenderPipelineDescriptor* const renderPipelineDescriptor = [[MTLRenderPipelineDescriptor alloc] init];
        device.SetResourceName(renderPipelineDescriptor, createInfo.name);

        // Configure pipeline descriptor's shaders
        [renderPipelineDescriptor setVertexFunction: metalVertexShader.GetEntryFunction()];
        if (createInfo.fragmentShader != nullptr)
        {
            SR_THROW_IF(createInfo.fragmentShader->GetBackendType() != RenderingBackendType::Metal, UnexpectedTypeError(SR_FORMAT("Cannot create graphics pipeline [{0}] with fragment shader [{1}], as its backend type differs from [RenderingBackendType::Metal]", createInfo.name, createInfo.fragmentShader->GetName())));
            const MetalShader& metalFragmentShader = static_cast<const MetalShader&>(*createInfo.fragmentShader);

            [renderPipelineDescriptor setFragmentFunction: metalFragmentShader.GetEntryFunction()];
            hasFragmentShader = true;
        }

        // Set sample count
        [renderPipelineDescriptor setRasterSampleCount: ImageSamplingToUInteger(createInfo.sampling)];

        // Configure blending & pixel formats
        for (NSUInteger i = 0; i < metalRenderPass.GetSubpassColorAttachmentCount(createInfo.subpassIndex); i++)
        {
            const MTLRenderPipelineColorAttachmentDescriptor* const colorAttachment = [renderPipelineDescriptor.colorAttachments objectAtIndexedSubscript: i];
            [colorAttachment setPixelFormat: ImageFormatToPixelFormat(metalRenderPass.GetSubpassColorAttachmentFormat(createInfo.subpassIndex, i))];
            [colorAttachment setBlendingEnabled:createInfo.blendMode != BlendMode::None];
            [colorAttachment setRgbBlendOperation:MTLBlendOperationAdd];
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
                case VertexInput::Float16:       { [[vertexDescriptor.attributes objectAtIndexedSubscript: i] setFormat: MTLVertexFormatHalf];             vertexStride += 1 * 4; break; }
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
        [[vertexDescriptor.layouts objectAtIndexedSubscript: MetalResourceTable::VERTEX_BUFFER_INDEX] setStride: vertexStride];
        [renderPipelineDescriptor setVertexDescriptor: vertexDescriptor];

        // Set depth testing
        if (subpassHasDepthAttachment)
        {
            MTLDepthStencilDescriptor* const depthStencilDescriptor = [[MTLDepthStencilDescriptor alloc] init];
            device.SetResourceName(depthStencilDescriptor, SR_FORMAT("Depth stencil state of graphics pipeline [{0}]", GetName()));
            [depthStencilDescriptor setDepthWriteEnabled: metalRenderPass.SubpassWritesDepthAttachment(createInfo.subpassIndex)];
            [depthStencilDescriptor setDepthCompareFunction: MTLCompareFunctionLessEqual];

            depthStencilState = [device.GetMetalDevice() newDepthStencilStateWithDescriptor: depthStencilDescriptor];
            [depthStencilDescriptor release];
        }

        // Mark vertex and bindless buffers as immutable
        [[[renderPipelineDescriptor vertexBuffers] objectAtIndexedSubscript: MetalResourceTable::VERTEX_BUFFER_INDEX] setMutability: MTLMutabilityImmutable];
        [[[renderPipelineDescriptor vertexBuffers] objectAtIndexedSubscript: MetalResourceTable::PUSH_CONSTANT_INDEX] setMutability: MTLMutabilityImmutable];
        [[[renderPipelineDescriptor vertexBuffers] objectAtIndexedSubscript: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_INDEX] setMutability: MTLMutabilityImmutable];
        [[[renderPipelineDescriptor fragmentBuffers] objectAtIndexedSubscript: MetalResourceTable::BINDLESS_ARGUMENT_BUFFER_INDEX] setMutability: MTLMutabilityImmutable];

        // Create pipeline
        NSError* error = nil;
        renderPipelineState = [device.GetMetalDevice() newRenderPipelineStateWithDescriptor: renderPipelineDescriptor error: &error];
        SR_THROW_IF(error != nil, UnknownDeviceError(SR_FORMAT("Could not create graphics pipeline [{0}]", createInfo.name)));

        [renderPipelineDescriptor release];
    }
    
    /* --- GETTER METHODS --- */

    std::string_view MetalGraphicsPipeline::GetName() const noexcept
    {
        return { [renderPipelineState.label UTF8String], [renderPipelineState.label length] };
    }

    /* --- DESTRUCTOR --- */

    MetalGraphicsPipeline::~MetalGraphicsPipeline() noexcept
    {
        [renderPipelineState release];
        if (depthStencilState != nil) [depthStencilState release];
    }

}