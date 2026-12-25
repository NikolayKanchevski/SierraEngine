//
// Created by Nikolay Kanchevski on 12.12.23.
//

#include "MetalCommandBuffer.h"

#include "MetalBuffer.h"
#include "MetalImage.h"
#include "MetalRenderPass.h"
#include "MetalFramebuffer.h"
#include "../Shaders/DrawIndirect.slang"

namespace Sierra
{

    /* --- CONVERSIONS --- */

    MTLRenderStages BufferCommandUsageToRenderStages(const BufferCommandUsage bufferCommandUsage)
    {
        switch (bufferCommandUsage)
        {
            case BufferCommandUsage::None:
            case BufferCommandUsage::DeviceRead:
            case BufferCommandUsage::DeviceWrite:
            case BufferCommandUsage::ComputeRead:
            case BufferCommandUsage::ComputeWrite:
            case BufferCommandUsage::HostRead:
            case BufferCommandUsage::HostWrite:          return 0;
            case BufferCommandUsage::VertexRead:
            case BufferCommandUsage::IndexRead:
            case BufferCommandUsage::IndirectRead:       // Draw arguments are read before vertices are processed, so waiting with vertices waits for them too
            case BufferCommandUsage::GraphicsRead:       return MTLRenderStageVertex;
            case BufferCommandUsage::GraphicsWrite:      return MTLRenderStageFragment;
            default:                                     break;
        }

        return 0;
    }

    MTLRenderStages ImageCommandUsageToRenderStages(const ImageCommandUsage imageCommandUsage)
    {
        switch (imageCommandUsage)
        {
            case ImageCommandUsage::None:
            case ImageCommandUsage::DeviceRead:
            case ImageCommandUsage::DeviceWrite:
            case ImageCommandUsage::ComputeRead:
            case ImageCommandUsage::ComputeWrite:
            case ImageCommandUsage::HostRead:
            case ImageCommandUsage::HostWrite:          return 0;
            case ImageCommandUsage::ColorRead:
            case ImageCommandUsage::ColorWrite:
            case ImageCommandUsage::DepthRead:
            case ImageCommandUsage::DepthWrite:
            case ImageCommandUsage::GraphicsWrite:
            case ImageCommandUsage::GraphicsRead:
            case ImageCommandUsage::Present:            return MTLRenderStageFragment;
            default:                                    break;
        }

        return 0;
    }

    /* --- CONSTRUCTORS --- */

    DeviceResult MetalQueue::CreateCommandBuffer(const CommandBufferCreateInfo& createInfo, std::unique_ptr<CommandBuffer>& outCommandBuffer) const
    {
        std::unique_ptr<MetalCommandBuffer> commandBuffer(new MetalCommandBuffer());
        commandBuffer->name = createInfo.name;
        commandBuffer->queue = this;

        // Since in Metal you cannot reuse a command buffer after submitting it, one is created upon every Begin() call

        // Timestamps are sampled at the boundaries of the stages of encoders, which is the only sampling point Apple GPUs support
        const id<MTLDevice> metalDevice = device->GetMetalDevice();
        if (device->IsFeatureEnabled(DeviceFeatures::TimestampQueries))
        {
            id<MTLCounterSet> timestampCounterSet = nil;
            for (id<MTLCounterSet> counterSet in [metalDevice counterSets])
            {
                if (![[counterSet name] isEqualToString: MTLCommonCounterSetTimestamp]) continue;
                timestampCounterSet = counterSet;
                break;
            }

            if (timestampCounterSet != nil)
            {
                const std::string label = SR_FORMAT("Timestamp sample buffer of command buffer [{0}]", createInfo.name);

                MTLCounterSampleBufferDescriptor* const sampleBufferDescriptor = [[MTLCounterSampleBufferDescriptor alloc] init];
                [sampleBufferDescriptor setCounterSet: timestampCounterSet];
                [sampleBufferDescriptor setStorageMode: MTLStorageModeShared];
                [sampleBufferDescriptor setSampleCount: MetalCommandBuffer::TIMESTAMP_SAMPLE_BUFFER_SIZE];
                [sampleBufferDescriptor setLabel: [NSString stringWithUTF8String: label.c_str()]];

                NSError* error = nil;
                commandBuffer->timestampSampleBuffer = [metalDevice newCounterSampleBufferWithDescriptor: sampleBufferDescriptor error: &error];
                if (commandBuffer->timestampSampleBuffer == nil) SR_WARNING("Could not create timestamp sample buffer of command buffer [{0}], so its timestamp regions will not be measured", createInfo.name);

                [sampleBufferDescriptor release];
            }
        }

        commandBuffer->recordedTimestampRegions.reserve(MetalCommandBuffer::MAX_TIMESTAMP_REGION_COUNT);
        commandBuffer->timestampRegions.reserve(MetalCommandBuffer::MAX_TIMESTAMP_REGION_COUNT);

        outCommandBuffer = std::move(commandBuffer);
        return DeviceResult::Success;
    }

    /* --- POLLING METHODS --- */

    CommandResult MetalCommandBuffer::Begin()
    {
        if (const CommandResult result = CommandBuffer::Begin(); result != CommandResult::Success)
            return result;

        // The previous recording has finished executing by now (as it must have been waited for before beginning again), so its timestamps are available
        ReadTimestampRegions();

        // Set up command buffer descriptor
        MTLCommandBufferDescriptor* const commandBufferDescriptor = [[MTLCommandBufferDescriptor alloc] init];
        #if SR_ENABLE_VALIDATION
            [commandBufferDescriptor setErrorOptions: MTLCommandBufferErrorOptionEncoderExecutionStatus];
        #endif

        // Create command buffer
        commandBuffer = [queue->GetMetalCommandQueue() commandBufferWithDescriptor: commandBufferDescriptor];
        [commandBufferDescriptor release];

        if (commandBuffer == nil)
            return Fail(CommandResult::Unknown, "Begin", "creation of Metal command buffer failed");
        queue->GetDevice().SetResourceName(commandBuffer, GetName());

        // NOTE: Its completion value is only assigned once submitted (as values must be signalled in the order of submission, which can differ from that of beginning), so until then, it remains that of its previous submission, which has completed
        recordingBeginSemaphoreSignalValue = completionSemaphoreValue.value;

        // Both clocks are sampled together, so that once the recording has executed, how many nanoseconds its GPU ticks amount to can be determined
        timestampSampleCount = 0;
        if (timestampSampleBuffer != nil) [queue->GetDevice().GetMetalDevice() sampleTimestamps: &recordingBeginCPUTimestamp gpuTimestamp: &recordingBeginGPUTimestamp];
        #if SR_ENABLE_LOGGING
            [commandBuffer addCompletedHandler: ^(id<MTLCommandBuffer> executedCommandBuffer)
            {
                if (executedCommandBuffer.error != nil) SR_ERROR("Could not execute command buffer [{0}]", std::string_view(executedCommandBuffer.label.UTF8String, executedCommandBuffer.label.length));
            }];
        #endif

        recording = true;
        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::End()
    {
        if (const CommandResult result = CommandBuffer::End(); result != CommandResult::Success)
        {
            if (recording) Discard();
            return result;
        }

        // No render encoder can be active, as render passes must have been ended by now
        EndComputeEncoder();
        EndBlitEncoder();

        initialVertexBufferOffset = 0;
        currentVertexBuffer = nullptr;

        initialIndexBufferOffset = 0;
        currentIndexBuffer = nullptr;

        recording = false;
        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::SynchronizeBufferUsage(const Buffer& buffer, const BufferSynchronizeInfo& synchronizeInfo)
    {
        if (const CommandResult result = CommandBuffer::SynchronizeBufferUsage(buffer, synchronizeInfo); result != CommandResult::Success)
            return result;

        const MetalBuffer& metalBuffer = static_cast<const MetalBuffer&>(buffer);

        // Without a previous usage, there is nothing to wait for
        if (synchronizeInfo.previousUsage == BufferCommandUsage::None) return CommandResult::Success;
        SynchronizeWithinEncoder(metalBuffer.GetMetalBuffer(), BufferCommandUsageToRenderStages(synchronizeInfo.previousUsage), BufferCommandUsageToRenderStages(synchronizeInfo.nextUsage));

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::SynchronizeImageUsage(const Image& image, const ImageSynchronizeInfo& synchronizeInfo)
    {
        if (const CommandResult result = CommandBuffer::SynchronizeImageUsage(image, synchronizeInfo); result != CommandResult::Success)
            return result;

        const MetalImage& metalImage = static_cast<const MetalImage&>(image);

        // Without a previous usage, there is nothing to wait for
        if (synchronizeInfo.previousUsage == ImageCommandUsage::None) return CommandResult::Success;
        SynchronizeWithinEncoder(metalImage.GetMetalTexture(), ImageCommandUsageToRenderStages(synchronizeInfo.previousUsage), ImageCommandUsageToRenderStages(synchronizeInfo.nextUsage));

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::CopyBufferToBuffer(const Buffer& sourceBuffer, const Buffer& destinationBuffer, const BufferToBufferCopyInfo& copyInfo)
    {
        if (const CommandResult result = CommandBuffer::CopyBufferToBuffer(sourceBuffer, destinationBuffer, copyInfo); result != CommandResult::Success)
            return result;

        const MetalBuffer& metalSourceBuffer = static_cast<const MetalBuffer&>(sourceBuffer);
        const MetalBuffer& metalDestinationBuffer = static_cast<const MetalBuffer&>(destinationBuffer);

        UpdateBlitEncoder();
        [currentBlitEncoder copyFromBuffer: metalSourceBuffer.GetMetalBuffer()
            sourceOffset: copyInfo.sourceOffset
            toBuffer: metalDestinationBuffer.GetMetalBuffer()
            destinationOffset: copyInfo.destinationOffset
            size: copyInfo.memorySize
        ];

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::CopyBufferToImage(const Buffer& sourceBuffer, const Image& destinationImage, const BufferToImageCopyInfo& copyInfo)
    {
        if (const CommandResult result = CommandBuffer::CopyBufferToImage(sourceBuffer, destinationImage, copyInfo); result != CommandResult::Success)
            return result;

        const MetalBuffer& metalSourceBuffer = static_cast<const MetalBuffer&>(sourceBuffer);
        const MetalImage& metalDestinationImage = static_cast<const MetalImage&>(destinationImage);

        // Source rows are tightly packed to the copied width (as on Vulkan, where bufferRowLength is 0), not to the image's, and compressed formats store a row of whole blocks
        const u8 blockSize = ImageFormatToBlockSize(destinationImage.GetFormat());
        const u64 sourceBytesPerRow = static_cast<u64>((copyInfo.pixelRange.width + blockSize - 1) / blockSize) * ImageFormatToBlockMemorySize(destinationImage.GetFormat());

        UpdateBlitEncoder();

        [currentBlitEncoder optimizeContentsForGPUAccess: metalDestinationImage.GetMetalTexture() slice: copyInfo.layer level: copyInfo.level];
        [currentBlitEncoder copyFromBuffer: metalSourceBuffer.GetMetalBuffer()
            sourceOffset: copyInfo.sourceOffset
            sourceBytesPerRow: sourceBytesPerRow
            sourceBytesPerImage: 0
            sourceSize: MTLSizeMake(copyInfo.pixelRange.width, copyInfo.pixelRange.height, copyInfo.pixelRange.depth)
            toTexture: metalDestinationImage.GetMetalTexture()
            destinationSlice: copyInfo.layer
            destinationLevel: copyInfo.level
            destinationOrigin: MTLOriginMake(copyInfo.destinationPixelOffset.x, copyInfo.destinationPixelOffset.y, copyInfo.destinationPixelOffset.z)
        ];

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::CopyImageToBuffer(const Image& sourceImage, const Buffer& destinationBuffer, const ImageToBufferCopyInfo& copyInfo)
    {
        if (const CommandResult result = CommandBuffer::CopyImageToBuffer(sourceImage, destinationBuffer, copyInfo); result != CommandResult::Success)
            return result;

        const MetalImage& metalSourceImage = static_cast<const MetalImage&>(sourceImage);
        const MetalBuffer& metalDestinationBuffer = static_cast<const MetalBuffer&>(destinationBuffer);

        // Destination rows are tightly packed to the copied width (as on Vulkan, where bufferRowLength is 0), and compressed formats store a row of whole blocks
        const u8 blockSize = ImageFormatToBlockSize(sourceImage.GetFormat());
        const u64 destinationBytesPerRow = static_cast<u64>((copyInfo.pixelRange.width + blockSize - 1) / blockSize) * ImageFormatToBlockMemorySize(sourceImage.GetFormat());

        UpdateBlitEncoder();
        [currentBlitEncoder copyFromTexture: metalSourceImage.GetMetalTexture()
            sourceSlice: copyInfo.layer
            sourceLevel: copyInfo.level
            sourceOrigin: MTLOriginMake(copyInfo.pixelOffset.x, copyInfo.pixelOffset.y, copyInfo.pixelOffset.z)
            sourceSize: MTLSizeMake(copyInfo.pixelRange.width, copyInfo.pixelRange.height, copyInfo.pixelRange.depth)
            toBuffer: metalDestinationBuffer.GetMetalBuffer()
            destinationOffset: copyInfo.destinationOffset
            destinationBytesPerRow: destinationBytesPerRow
            destinationBytesPerImage: 0
        ];

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::GenerateMipMapsForImage(const Image& image)
    {
        if (const CommandResult result = CommandBuffer::GenerateMipMapsForImage(image); result != CommandResult::Success)
            return result;

        const MetalImage& metalImage = static_cast<const MetalImage&>(image);
        if (metalImage.GetLevelCount() == 1)
        {
            SR_WARNING("Did not generate any mip maps for image [{0}], as it only contains a single level.", metalImage.GetName());
            return CommandResult::Success;
        }

        UpdateBlitEncoder();
        [currentBlitEncoder optimizeContentsForGPUAccess: metalImage.GetMetalTexture()];
        [currentBlitEncoder generateMipmapsForTexture: metalImage.GetMetalTexture()];

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::PushConstants(const std::span<const u8> buffer)
    {
        if (const CommandResult result = CommandBuffer::PushConstants(buffer); result != CommandResult::Success)
            return result;

        // Graphics pipelines can only be bound within render passes, and compute ones only outside of them, so only one of the two is ever bound
        if (currentGraphicsPipeline != nullptr)
        {
            [currentRenderEncoder setVertexBytes: buffer.data() length: buffer.size() atIndex: MetalResourceTable::PUSH_CONSTANT_INDEX];
            if (currentGraphicsPipeline->HasFragmentShader()) [currentRenderEncoder setFragmentBytes: buffer.data() length: buffer.size() atIndex: MetalResourceTable::PUSH_CONSTANT_INDEX];
        }
        else
        {
            [currentComputeEncoder setBytes: buffer.data() length: buffer.size() atIndex: MetalResourceTable::PUSH_CONSTANT_INDEX];
        }

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::BeginRenderPass(const RenderPass& renderPass, const Framebuffer& framebuffer)
    {
        if (const CommandResult result = CommandBuffer::BeginRenderPass(renderPass, framebuffer); result != CommandResult::Success)
            return result;

        const MetalRenderPass& metalRenderPass = static_cast<const MetalRenderPass&>(renderPass);
        const MetalFramebuffer& metalFramebuffer = static_cast<const MetalFramebuffer&>(framebuffer);

        for (size i = 0; i < metalFramebuffer.GetAttachments().size(); i++)
        {
            const FramebufferAttachment& attachment = metalFramebuffer.GetAttachments()[i];
            for (MTLRenderPassAttachmentDescriptor* const renderPassAttachmentDescriptor : metalRenderPass.GetAttachmentReferences(i))
            {
                const MetalImage& metalImage = static_cast<const MetalImage&>(attachment.image);
                [renderPassAttachmentDescriptor setTexture: metalImage.GetMetalTexture()];

                switch (metalImage.GetFormat())
                {
                    case ImageFormat::D16_UNorm:
                    case ImageFormat::D32_Float:
                    {
                        [reinterpret_cast<MTLRenderPassDepthAttachmentDescriptor*>(renderPassAttachmentDescriptor) setClearDepth: attachment.clearValue.depth];
                        break;
                    }
                    default:
                    {
                        const ClearColorValue& color = attachment.clearValue.color;

                        MTLClearColor clearColor;
                        if (IsImageFormatUnsignedInteger(metalImage.GetFormat()))
                        {
                            clearColor = MTLClearColorMake(color.unsignedInteger[0], color.unsignedInteger[1], color.unsignedInteger[2], color.unsignedInteger[3]);
                        }
                        else if (IsImageFormatSignedInteger(metalImage.GetFormat()))
                        {
                            clearColor = MTLClearColorMake(color.signedInteger[0], color.signedInteger[1], color.signedInteger[2], color.signedInteger[3]);
                        }
                        else
                        {
                            clearColor = MTLClearColorMake(color.floatingPoint[0], color.floatingPoint[1], color.floatingPoint[2], color.floatingPoint[3]);
                        }

                        [reinterpret_cast<MTLRenderPassColorAttachmentDescriptor*>(renderPassAttachmentDescriptor) setClearColor: clearColor];
                        break;
                    }
                }

                if (const MetalImage* metalResolveImage = reinterpret_cast<const MetalImage*>(attachment.resolveImage); metalResolveImage != nullptr)
                {
                    [renderPassAttachmentDescriptor setTexture: metalResolveImage->GetMetalTexture()];
                    [renderPassAttachmentDescriptor setResolveTexture: metalImage.GetMetalTexture()];
                }
            }
        }

        // End any prior transfer and compute operations
        EndBlitEncoder();
        EndComputeEncoder();

        currentSubpass = 0;
        currentRenderPass = &metalRenderPass;
        currentFramebuffer = &metalFramebuffer;

        BeginSubpassEncoder();
        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::BeginNextSubpass()
    {
        if (const CommandResult result = CommandBuffer::BeginNextSubpass(); result != CommandResult::Success)
            return result;

        // End previous subpass (every subpass is encoded as a separate Metal render pass, and only one encoder can be active at a time)
        EndRenderEncoder();

        currentSubpass++;
        BeginSubpassEncoder();

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::EndRenderPass()
    {
        if (const CommandResult result = CommandBuffer::EndRenderPass(); result != CommandResult::Success)
            return result;

        EndRenderEncoder();

        currentSubpass = 0;
        currentRenderPass = nullptr;
        currentFramebuffer = nullptr;

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::SetScissor(u32x4 scissor)
    {
        if (const CommandResult result = CommandBuffer::SetScissor(scissor); result != CommandResult::Success)
            return result;

        scissor.z = glm::min(static_cast<u32>(currentRenderPass->GetSubpassRenderPass(currentSubpass).renderTargetWidth) - scissor.x, scissor.z);
        scissor.w = glm::min(static_cast<u32>(currentRenderPass->GetSubpassRenderPass(currentSubpass).renderTargetHeight) - scissor.y, scissor.w);
        [currentRenderEncoder setScissorRect: { scissor.x, scissor.y, scissor.z, scissor.w }];

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::BindPipeline(const GraphicsPipeline& graphicsPipeline)
    {
        if (const CommandResult result = CommandBuffer::BindPipeline(graphicsPipeline); result != CommandResult::Success)
            return result;

        const MetalGraphicsPipeline& metalGraphicsPipeline = static_cast<const MetalGraphicsPipeline&>(graphicsPipeline);

        // Bind pipeline and set appropriate settings
        [currentRenderEncoder setCullMode: metalGraphicsPipeline.GetCullMode()];
        [currentRenderEncoder setTriangleFillMode: metalGraphicsPipeline.GetTriangleFillMode()];
        [currentRenderEncoder setFrontFacingWinding: metalGraphicsPipeline.GetWinding()];
        [currentRenderEncoder setRenderPipelineState: metalGraphicsPipeline.GetRenderPipelineState()];
        if (metalGraphicsPipeline.GetDepthStencilState() != nil) [currentRenderEncoder setDepthStencilState: metalGraphicsPipeline.GetDepthStencilState()];

        currentGraphicsPipeline = &metalGraphicsPipeline;
        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::BindVertexBuffer(const Buffer& vertexBuffer, const u64 offset)
    {
        if (const CommandResult result = CommandBuffer::BindVertexBuffer(vertexBuffer, offset); result != CommandResult::Success)
            return result;

        const MetalBuffer& metalVertexBuffer = static_cast<const MetalBuffer&>(vertexBuffer);

        // Outside of render passes, it is only bound once the next subpass is begun
        [currentRenderEncoder setVertexBuffer: metalVertexBuffer.GetMetalBuffer() offset: offset atIndex: MetalResourceTable::VERTEX_BUFFER_INDEX];

        currentVertexBuffer = &metalVertexBuffer;
        initialVertexBufferOffset = offset;

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::BindIndexBuffer(const Buffer& indexBuffer, const u64 offset)
    {
        if (const CommandResult result = CommandBuffer::BindIndexBuffer(indexBuffer, offset); result != CommandResult::Success)
            return result;

        currentIndexBuffer = &static_cast<const MetalBuffer&>(indexBuffer);
        initialIndexBufferOffset = offset;

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::Draw(const u32 vertexCount, const u64 vertexOffset, const u32 firstInstance)
    {
        if (const CommandResult result = CommandBuffer::Draw(vertexCount, vertexOffset, firstInstance); result != CommandResult::Success)
            return result;

        const u64 vertexBufferOffset = initialVertexBufferOffset + (vertexOffset * currentGraphicsPipeline->GetVertexStride());
        if (currentVertexBuffer != nullptr && vertexBufferOffset >= currentVertexBuffer->GetMemorySize())
            return Fail(CommandResult::InvalidRange, "Draw");

        // The offset is always set (even when zero), as the encoder otherwise keeps that of the previous draw
        if (currentVertexBuffer != nullptr) [currentRenderEncoder setVertexBufferOffset: vertexBufferOffset atIndex: MetalResourceTable::VERTEX_BUFFER_INDEX];
        [currentRenderEncoder drawPrimitives: MTLPrimitiveTypeTriangle vertexStart: 0 vertexCount: vertexCount instanceCount: 1 baseInstance: firstInstance];

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::DrawIndexed(const u32 indexCount, const u64 indexOffset, const u64 vertexOffset, const u32 firstInstance)
    {
        if (const CommandResult result = CommandBuffer::DrawIndexed(indexCount, indexOffset, vertexOffset, firstInstance); result != CommandResult::Success)
            return result;

        // Unlike on Vulkan, the offset the index buffer was bound at is applied here, so it is validated together with the index offset
        const u64 indexBufferOffset = initialIndexBufferOffset + indexOffset * sizeof(u32);
        if (indexBufferOffset >= currentIndexBuffer->GetMemorySize())
            return Fail(CommandResult::InvalidRange, "DrawIndexed");

        const u64 vertexBufferOffset = initialVertexBufferOffset + vertexOffset * currentGraphicsPipeline->GetVertexStride();
        if (currentVertexBuffer != nullptr && vertexBufferOffset >= currentVertexBuffer->GetMemorySize())
            return Fail(CommandResult::InvalidRange, "DrawIndexed");

        // The offset is always set (even when zero), as the encoder otherwise keeps that of the previous draw
        if (currentVertexBuffer != nullptr) [currentRenderEncoder setVertexBufferOffset: vertexBufferOffset atIndex: MetalResourceTable::VERTEX_BUFFER_INDEX];
        [currentRenderEncoder drawIndexedPrimitives: MTLPrimitiveTypeTriangle indexCount: indexCount indexType: MTLIndexTypeUInt32 indexBuffer: currentIndexBuffer->GetMetalBuffer() indexBufferOffset: indexBufferOffset instanceCount: 1 baseVertex: 0 baseInstance: firstInstance];

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::DrawIndirect(const Buffer& buffer, const u64 offset, const u32 drawCount)
    {
        static_assert(sizeof(DrawIndirectCommandData) == sizeof(MTLDrawPrimitivesIndirectArguments), "Layout of [DrawIndirectCommandData] must match that of [MTLDrawPrimitivesIndirectArguments]");

        if (const CommandResult result = CommandBuffer::DrawIndirect(buffer, offset, drawCount); result != CommandResult::Success)
            return result;

        const MetalBuffer& metalBuffer = static_cast<const MetalBuffer&>(buffer);

        // Commands offset vertices themselves, so the one direct draws may have left on the encoder is undone
        if (currentVertexBuffer != nullptr)
            [currentRenderEncoder setVertexBufferOffset: initialVertexBufferOffset atIndex: MetalResourceTable::VERTEX_BUFFER_INDEX];

        // Metal reads one command per call, so draws are issued one by one
        for (u32 i = 0; i < drawCount; i++)
        {
            [currentRenderEncoder drawPrimitives: MTLPrimitiveTypeTriangle indirectBuffer: metalBuffer.GetMetalBuffer() indirectBufferOffset: offset + static_cast<u64>(i) * sizeof(DrawIndirectCommandData)];
        }

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::DrawIndexedIndirect(const Buffer& buffer, const u64 offset, const u32 drawCount)
    {
        static_assert(sizeof(DrawIndexedIndirectCommandData) == sizeof(MTLDrawIndexedPrimitivesIndirectArguments), "Layout of [DrawIndexedIndirectCommandData] must match that of [MTLDrawIndexedPrimitivesIndirectArguments]");

        if (const CommandResult result = CommandBuffer::DrawIndexedIndirect(buffer, offset, drawCount); result != CommandResult::Success)
            return result;

        const MetalBuffer& metalBuffer = static_cast<const MetalBuffer&>(buffer);

        // Commands offset vertices themselves (through their base vertex), so the one direct draws may have left on the encoder is undone
        if (currentVertexBuffer != nullptr) [currentRenderEncoder setVertexBufferOffset: initialVertexBufferOffset atIndex: MetalResourceTable::VERTEX_BUFFER_INDEX];

        // Metal reads one command per call, so draws are issued one by one, each also offset by where the index buffer was bound (commands only hold their first index)
        for (u32 i = 0; i < drawCount; i++)
        {
            [currentRenderEncoder drawIndexedPrimitives: MTLPrimitiveTypeTriangle indexType: MTLIndexTypeUInt32 indexBuffer: currentIndexBuffer->GetMetalBuffer() indexBufferOffset: initialIndexBufferOffset indirectBuffer: metalBuffer.GetMetalBuffer() indirectBufferOffset: offset + static_cast<u64>(i) * sizeof(DrawIndexedIndirectCommandData)];
        }

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::BindPipeline(const ComputePipeline& computePipeline)
    {
        if (const CommandResult result = CommandBuffer::BindPipeline(computePipeline); result != CommandResult::Success)
            return result;

        const MetalComputePipeline& metalComputePipeline = static_cast<const MetalComputePipeline&>(computePipeline);

        // Pipelines bound one after another share an encoder, which is only begun for the first of them
        if (currentComputeEncoder == nil)
        {
            // End any prior transfer operations
            EndBlitEncoder();

            // Set up compute pass descriptor (sampling the start and end of the encoder, if within a timestamp region)
            MTLComputePassDescriptor* const computePassDescriptor = [MTLComputePassDescriptor computePassDescriptor];
            [computePassDescriptor setDispatchType: MTLDispatchTypeConcurrent];

            u32 firstTimestampSample = 0;
            if (ReserveTimestampSamples(2, firstTimestampSample))
            {
                MTLComputePassSampleBufferAttachmentDescriptor* const sampleBufferAttachment = [[computePassDescriptor sampleBufferAttachments] objectAtIndexedSubscript: 0];
                [sampleBufferAttachment setSampleBuffer: timestampSampleBuffer];
                [sampleBufferAttachment setStartOfEncoderSampleIndex: firstTimestampSample];
                [sampleBufferAttachment setEndOfEncoderSampleIndex: firstTimestampSample + 1];
            }

            // Begin encoding compute commands, once everything encoded before is done
            currentComputeEncoder = [commandBuffer computeCommandEncoderWithDescriptor: computePassDescriptor];
            queue->GetDevice().SetResourceName(currentComputeEncoder, SR_FORMAT("Compute encoder of command buffer [{0}]", GetName()));
            [currentComputeEncoder waitForFence: queue->GetEncoderFence()];

            // Bind bindless argument buffer (every resource accessible from shaders lives in the one of the device, so it is always bound)
            queue->GetDevice().GetResourceTable().BindToComputeEncoder(currentComputeEncoder);
        }

        // Assign provided compute pipeline
        [currentComputeEncoder setComputePipelineState: metalComputePipeline.GetComputePipelineState()];
        currentComputePipeline = &metalComputePipeline;

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::Dispatch(const u32x3 workGroupCount)
    {
        if (const CommandResult result = CommandBuffer::Dispatch(workGroupCount); result != CommandResult::Success)
            return result;

        const u32x3 maxWorkGroupCount = queue->GetDevice().GetLimits().maxWorkGroupCount;
        if (workGroupCount.x > maxWorkGroupCount.x || workGroupCount.y > maxWorkGroupCount.y || workGroupCount.z > maxWorkGroupCount.z)
            return Fail(CommandResult::LimitExceeded, "Dispatch");

        // Metal shaders do not declare how many threads their work groups have, so it is given with every dispatch
        const u32x3 workGroupSize = currentComputePipeline->GetWorkGroupSize();
        [currentComputeEncoder dispatchThreadgroups: MTLSizeMake(workGroupCount.x, workGroupCount.y, workGroupCount.z) threadsPerThreadgroup: MTLSizeMake(workGroupSize.x, workGroupSize.y, workGroupSize.z)];

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::BeginDebugRegion(const std::string_view regionName, const f32x4 color)
    {
        if (const CommandResult result = CommandBuffer::BeginDebugRegion(regionName, color); result != CommandResult::Success)
            return result;

        NSString* const group = [[NSString alloc] initWithBytes: regionName.data() length: regionName.size() encoding: NSUTF8StringEncoding];
        [commandBuffer pushDebugGroup: group];
        [group release];

        debugRegionBegan = true;
        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::InsertDebugMarker(const std::string_view markerName, const f32x4 color)
    {
        if (const CommandResult result = CommandBuffer::InsertDebugMarker(markerName, color); result != CommandResult::Success)
            return result;

        NSString* const signpost = [[NSString alloc] initWithBytes: markerName.data() length: markerName.size() encoding: NSUTF8StringEncoding];
        [currentRenderEncoder insertDebugSignpost: signpost];
        [signpost release];

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::EndDebugRegion()
    {
        if (const CommandResult result = CommandBuffer::EndDebugRegion(); result != CommandResult::Success)
            return result;

        [commandBuffer popDebugGroup];

        debugRegionBegan = false;
        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::BeginTimestampRegion(const std::string_view regionName)
    {
        if (const CommandResult result = CommandBuffer::BeginTimestampRegion(regionName); result != CommandResult::Success)
            return result;

        // Encoders are only sampled when begun, so transfers and dispatches recorded before the region must not carry on into it within the same encoder
        EndComputeEncoder();
        EndBlitEncoder();

        recordedTimestampRegions.push_back({ .name = std::string(regionName) });
        timestampRegionBegan = true;

        return CommandResult::Success;
    }

    CommandResult MetalCommandBuffer::EndTimestampRegion()
    {
        if (const CommandResult result = CommandBuffer::EndTimestampRegion(); result != CommandResult::Success)
            return result;

        // Transfers and dispatches recorded within the region must not carry on past it within the same encoder, whose end sample would then include what follows
        EndComputeEncoder();
        EndBlitEncoder();

        timestampRegionBegan = false;
        return CommandResult::Success;
    }

    /* --- PRIVATE METHODS --- */

    void MetalCommandBuffer::UpdateBlitEncoder()
    {
        if (currentBlitEncoder != nil) return;

        // End any prior compute operations (no render encoder can be active, as transfers can only be recorded outside of render passes)
        EndComputeEncoder();

        // Set up blit pass descriptor (sampling the start and end of the encoder, if within a timestamp region)
        MTLBlitPassDescriptor* const blitPassDescriptor = [MTLBlitPassDescriptor blitPassDescriptor];

        u32 firstTimestampSample = 0;
        if (ReserveTimestampSamples(2, firstTimestampSample))
        {
            MTLBlitPassSampleBufferAttachmentDescriptor* const sampleBufferAttachment = [[blitPassDescriptor sampleBufferAttachments] objectAtIndexedSubscript: 0];
            [sampleBufferAttachment setSampleBuffer: timestampSampleBuffer];
            [sampleBufferAttachment setStartOfEncoderSampleIndex: firstTimestampSample];
            [sampleBufferAttachment setEndOfEncoderSampleIndex: firstTimestampSample + 1];
        }

        currentBlitEncoder = [commandBuffer blitCommandEncoderWithDescriptor: blitPassDescriptor];
        queue->GetDevice().SetResourceName(currentBlitEncoder, "Transfer encoder");
        [currentBlitEncoder waitForFence: queue->GetEncoderFence()];
    }

    void MetalCommandBuffer::BeginSubpassEncoder()
    {
        MTLRenderPassDescriptor* const subpass = currentRenderPass->GetSubpassRenderPass(currentSubpass);
        [subpass setRenderTargetWidth: currentFramebuffer->GetWidth()];
        [subpass setRenderTargetHeight: currentFramebuffer->GetHeight()];

        // Sample the start and end of both of its stages, as either may not run (such as vertex stages of subpasses with no draws)
        u32 firstTimestampSample = 0;
        const bool sampleTimestamps = ReserveTimestampSamples(4, firstTimestampSample);
        MTLRenderPassSampleBufferAttachmentDescriptor* const sampleBufferAttachment = [[subpass sampleBufferAttachments] objectAtIndexedSubscript: 0];
        if (sampleTimestamps)
        {
            [sampleBufferAttachment setSampleBuffer: timestampSampleBuffer];
            [sampleBufferAttachment setStartOfVertexSampleIndex: firstTimestampSample];
            [sampleBufferAttachment setEndOfVertexSampleIndex: firstTimestampSample + 1];
            [sampleBufferAttachment setStartOfFragmentSampleIndex: firstTimestampSample + 2];
            [sampleBufferAttachment setEndOfFragmentSampleIndex: firstTimestampSample + 3];
        }

        // Begin encoding next subpass, once everything encoded before it is done (which includes what previous subpasses have written)
        currentRenderEncoder = [commandBuffer renderCommandEncoderWithDescriptor: subpass];

        // The descriptor is shared by every command buffer using the render pass, so later subpasses must not sample into this one's buffer
        if (sampleTimestamps)
        {
            [sampleBufferAttachment setSampleBuffer: nil];
            [sampleBufferAttachment setStartOfVertexSampleIndex: MTLCounterDontSample];
            [sampleBufferAttachment setEndOfVertexSampleIndex: MTLCounterDontSample];
            [sampleBufferAttachment setStartOfFragmentSampleIndex: MTLCounterDontSample];
            [sampleBufferAttachment setEndOfFragmentSampleIndex: MTLCounterDontSample];
        }
        queue->GetDevice().SetResourceName(currentRenderEncoder, SR_FORMAT("Render encoder for render pass [{0}]", GetName()));
        [currentRenderEncoder waitForFence: queue->GetEncoderFence() beforeStages: MTLRenderStageVertex | MTLRenderStageFragment];

        // Bind inputs at the texture indices of their order within the subpass, which is where shaders read them from (see SIERRA_INPUT_ATTACHMENT in Sierra.slang)
        const std::span<const u32> inputs = currentRenderPass->GetSubpassInputs(currentSubpass);
        for (size i = 0; i < inputs.size(); i++)
        {
            const MetalImage& inputImage = static_cast<const MetalImage&>(currentFramebuffer->GetAttachments()[inputs[i]].image);
            [currentRenderEncoder setFragmentTexture: inputImage.GetMetalTexture() atIndex: i];
        }

        // Define viewport
        const MTLViewport viewport
        {
            .originX = 0.0f,
            .originY = 0.0f,
            .width = static_cast<f64>(subpass.renderTargetWidth),
            .height = static_cast<f64>(subpass.renderTargetHeight),
            .znear = 0.0f,
            .zfar = 1.0f
        };

        // Set viewport
        [currentRenderEncoder setViewport: viewport];

        // Define scissor
        const MTLScissorRect scissor
        {
            .x = 0,
            .y = 0,
            .width = static_cast<u64>(subpass.renderTargetWidth),
            .height = static_cast<u64>(subpass.renderTargetHeight)
        };

        // Set scissor
        [currentRenderEncoder setScissorRect: scissor];

        // Bind bindless argument buffer (every resource accessible from shaders lives in the one of the device, so it is always bound)
        queue->GetDevice().GetResourceTable().BindToRenderEncoder(currentRenderEncoder);

        // Re-bind assigned vertex buffer
        if (currentVertexBuffer != nullptr) [currentRenderEncoder setVertexBuffer: currentVertexBuffer->GetMetalBuffer() offset: initialVertexBufferOffset atIndex: MetalResourceTable::VERTEX_BUFFER_INDEX];
    }

    void MetalCommandBuffer::EndRenderEncoder()
    {
        if (currentRenderEncoder == nil) return;

        [currentRenderEncoder updateFence: queue->GetEncoderFence() afterStages: MTLRenderStageVertex | MTLRenderStageFragment];
        [currentRenderEncoder endEncoding];
        currentRenderEncoder = nil;

        currentGraphicsPipeline = nullptr;
    }

    void MetalCommandBuffer::EndComputeEncoder()
    {
        if (currentComputeEncoder == nil) return;

        [currentComputeEncoder updateFence: queue->GetEncoderFence()];
        [currentComputeEncoder endEncoding];
        currentComputeEncoder = nil;

        currentComputePipeline = nullptr;
    }

    void MetalCommandBuffer::EndBlitEncoder()
    {
        if (currentBlitEncoder == nil) return;

        [currentBlitEncoder updateFence: queue->GetEncoderFence()];
        [currentBlitEncoder endEncoding];
        currentBlitEncoder = nil;
    }

    void MetalCommandBuffer::SynchronizeWithinEncoder(const MTLResource* resource, const u64 afterRenderStages, const u64 beforeRenderStages)
    {
        const id<MTLResource> metalResource = (__bridge id<MTLResource>) resource;
        if (currentRenderEncoder != nil)
        {
            // Only usages within render passes have render stages, and anything else was done by an encoder before the current one
            if (afterRenderStages == 0 || beforeRenderStages == 0) return;
            [currentRenderEncoder memoryBarrierWithResources: &metalResource count: 1 afterStages: afterRenderStages beforeStages: beforeRenderStages];
        }
        else if (currentComputeEncoder != nil)
        {
            // Dispatches of compute encoders run concurrently
            [currentComputeEncoder memoryBarrierWithResources: &metalResource count: 1];
        }
        else
        {
            // Blit encoders have no barriers, so following transfers go into a new encoder, which waits for this one
            EndBlitEncoder();
        }
    }

    bool MetalCommandBuffer::ReserveTimestampSamples(const u32 sampleCount, u32& outFirstSample)
    {
        if (!timestampRegionBegan || timestampSampleBuffer == nil) return false;

        // Once samples run out, the region cannot be measured in full, so it is not measured at all
        RecordedTimestampRegion& timestampRegion = recordedTimestampRegions.back();
        if (timestampSampleCount + sampleCount > TIMESTAMP_SAMPLE_BUFFER_SIZE)
        {
            timestampRegion.complete = false;
            return false;
        }

        // Regions cannot be nested, so samples of all encoders within one are consecutive
        if (timestampRegion.sampleCount == 0) timestampRegion.firstSample = timestampSampleCount;
        timestampRegion.sampleCount += sampleCount;

        outFirstSample = timestampSampleCount;
        timestampSampleCount += sampleCount;
        return true;
    }

    void MetalCommandBuffer::Discard()
    {
        // Encoders must be ended before their command buffer is let go of, which is never committed
        EndRenderEncoder();
        EndComputeEncoder();
        EndBlitEncoder();
        commandBuffer = nil;

        currentSubpass = 0;
        currentRenderPass = nullptr;
        currentFramebuffer = nullptr;

        initialVertexBufferOffset = 0;
        currentVertexBuffer = nullptr;
        initialIndexBufferOffset = 0;
        currentIndexBuffer = nullptr;

        debugRegionBegan = false;
        timestampRegionBegan = false;
        timestampSampleCount = 0;
        recordedTimestampRegions.clear(); // Discarded regions are never executed, so they must not be read

        recording = false;
    }

    void MetalCommandBuffer::ReadTimestampRegions()
    {
        timestampRegions.clear();

        // Samples are only written once the recording has been submitted and has finished executing
        const bool recordingExecuted = completionSemaphoreValue.semaphore != nil && completionSemaphoreValue.value != recordingBeginSemaphoreSignalValue && completionSemaphoreValue.semaphore.signaledValue >= completionSemaphoreValue.value;
        if (timestampSampleBuffer == nil || timestampSampleCount == 0 || !recordingExecuted)
        {
            recordedTimestampRegions.clear();
            return;
        }

        NSData* const sampleData = [timestampSampleBuffer resolveCounterRange: NSMakeRange(0, timestampSampleCount)];
        if (sampleData == nil)
        {
            recordedTimestampRegions.clear();
            return;
        }

        const MTLCounterResultTimestamp* const samples = static_cast<const MTLCounterResultTimestamp*>([sampleData bytes]);
        const size resolvedSampleCount = [sampleData length] / sizeof(MTLCounterResultTimestamp);

        // GPU ticks are converted to nanoseconds by how far both clocks have advanced since the recording was begun (the CPU one counting nanoseconds)
        MTLTimestamp currentCPUTimestamp = 0;
        MTLTimestamp currentGPUTimestamp = 0;
        [queue->GetDevice().GetMetalDevice() sampleTimestamps: &currentCPUTimestamp gpuTimestamp: &currentGPUTimestamp];
        const f64 nanosecondsPerTick = currentGPUTimestamp > recordingBeginGPUTimestamp ? static_cast<f64>(currentCPUTimestamp - recordingBeginCPUTimestamp) / static_cast<f64>(currentGPUTimestamp - recordingBeginGPUTimestamp) : 1.0;

        for (RecordedTimestampRegion& timestampRegion : recordedTimestampRegions)
        {
            if (!timestampRegion.complete || timestampRegion.sampleCount == 0) continue;

            // Stages which did not run are left unsampled (such as vertex stages of subpasses with no draws), so the region spans from its earliest to its latest valid sample
            u64 startTimestamp = std::numeric_limits<u64>::max();
            u64 endTimestamp = 0;
            for (size i = timestampRegion.firstSample; i < glm::min<size>(timestampRegion.firstSample + timestampRegion.sampleCount, resolvedSampleCount); i++)
            {
                const u64 timestamp = samples[i].timestamp;
                if (timestamp == 0 || timestamp == MTLCounterErrorValue) continue;

                startTimestamp = std::min(startTimestamp, timestamp);
                endTimestamp = std::max(endTimestamp, timestamp);
            }
            if (endTimestamp < startTimestamp) continue;

            timestampRegions.push_back({ .name = std::move(timestampRegion.name), .duration = { static_cast<f64>(endTimestamp - startTimestamp) * nanosecondsPerTick / 1'000'000.0 } });
        }

        recordedTimestampRegions.clear();
    }

    /* --- DESTRUCTOR --- */

    MetalCommandBuffer::~MetalCommandBuffer()
    {
        [timestampSampleBuffer release];
    }

}
