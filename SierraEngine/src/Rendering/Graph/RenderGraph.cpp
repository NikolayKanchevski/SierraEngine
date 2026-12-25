//
// Created by Nikolay Kanchevski on 12.2.26.
//

#include "RenderGraph.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] Sierra::Dimensions2D ScaleDimensions(const Sierra::Dimensions2D dimensions, const f32 scale)
        {
            return
            {
                .width = std::max(static_cast<u32>(static_cast<f32>(dimensions.width) * scale), 1U),
                .height = std::max(static_cast<u32>(static_cast<f32>(dimensions.height) * scale), 1U)
            };
        }

        [[nodiscard]] Sierra::ImageUsage GetExportImageUsage(const Sierra::ImageCommandUsage usage)
        {
            switch (usage)
            {
                case Sierra::ImageCommandUsage::DeviceRead:       return Sierra::ImageUsage::SourceMemory;
                case Sierra::ImageCommandUsage::GraphicsRead:     return Sierra::ImageUsage::Sample;
                default:                                          break;
            }

            return Sierra::ImageUsage::Undefined;
        }

        [[nodiscard]] Sierra::BufferUsage GetExportBufferUsage(const Sierra::BufferCommandUsage usage)
        {
            switch (usage)
            {
                case Sierra::BufferCommandUsage::DeviceRead:      return Sierra::BufferUsage::SourceMemory;
                case Sierra::BufferCommandUsage::GraphicsRead:
                case Sierra::BufferCommandUsage::ComputeRead:     return Sierra::BufferUsage::Storage;
                default:                                          break;
            }

            return Sierra::BufferUsage::Undefined;
        }
    }

    /* --- CONSTRUCTORS --- */

    RenderGraph::RenderGraph(const RenderGraphCreateInfo& createInfo)
        : name(createInfo.name), output(createInfo.layout.GetOutput())
    {
        const RenderGraphLayout& layout = createInfo.layout;

        APP_THROW_IF(layout.passes.empty(), Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as it has no passes", name)));
        APP_THROW_IF(!output.has_value(), Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as its output image has not been set", name)));

        // Merge consecutive graphics passes, which then become subpasses of a shared render pass, while every compute pass is a step of its own
        const std::vector<std::vector<u32>> passGroups = GroupPasses(layout);

        // Find out how every image and buffer is used, and which steps use every image
        std::vector<Sierra::ImageUsage> imageUsages(layout.images.size(), Sierra::ImageUsage::Undefined);
        std::vector<u32> firstSteps(layout.images.size(), std::numeric_limits<u32>::max());
        std::vector<u32> lastSteps(layout.images.size(), 0);
        std::vector<Sierra::BufferUsage> bufferUsages(layout.buffers.size(), Sierra::BufferUsage::Undefined);
        for (u32 i = 0; i < passGroups.size(); i++)
        {
            for (const u32 passIndex : passGroups[i])
            {
                const RenderGraphLayout::PassDeclaration& pass = layout.passes[passIndex];

                std::vector<u32> passImages = GetPassAttachments(pass);
                passImages.insert(passImages.end(), pass.samples.begin(), pass.samples.end());
                passImages.insert(passImages.end(), pass.imageReads.begin(), pass.imageReads.end());
                passImages.insert(passImages.end(), pass.imageWrites.begin(), pass.imageWrites.end());
                for (const u32 image : passImages)
                {
                    firstSteps[image] = std::min(firstSteps[image], i);
                    lastSteps[image] = std::max(lastSteps[image], i);
                }

                for (const u32 input : pass.inputs)
                    imageUsages[input] |= Sierra::ImageUsage::InputAttachment;

                if (pass.depth.has_value()) imageUsages[*pass.depth] |= Sierra::ImageUsage::DepthAttachment;
                for (const u32 sample : pass.samples) imageUsages[sample] |= Sierra::ImageUsage::Sample;

                for (const u32 target : pass.outputs)
                    imageUsages[target] |= Sierra::ImageUsage::ColorAttachment;

                for (const u32 image : pass.imageReads) imageUsages[image] |= Sierra::ImageUsage::Sample;
                for (const u32 image : pass.imageWrites) imageUsages[image] |= Sierra::ImageUsage::Storage;

                for (const u32 buffer : pass.indirectBuffers) bufferUsages[buffer] |= Sierra::BufferUsage::Indirect;
                for (const u32 buffer : pass.bufferReads) bufferUsages[buffer] |= Sierra::BufferUsage::Storage;
                for (const u32 buffer : pass.bufferWrites) bufferUsages[buffer] |= Sierra::BufferUsage::Storage;
            }
        }
        // Output is exported to whoever samples it once the graph executes
        const RenderGraphLayout::ImageDeclaration& outputDeclaration = layout.images[std::to_underlying(*output)];
        APP_THROW_IF(outputDeclaration.exportUsage != Sierra::ImageCommandUsage::None && outputDeclaration.exportUsage != Sierra::ImageCommandUsage::GraphicsRead, Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as its output image [{1}] is exported with a usage other than [ImageCommandUsage::GraphicsRead], which outputs are sampled with", name, outputDeclaration.name)));

        images.resize(layout.images.size());
        for (size i = 0; i < images.size(); i++)
        {
            const RenderGraphLayout::ImageDeclaration& image = layout.images[i];
            APP_THROW_IF(imageUsages[i] == Sierra::ImageUsage::Undefined, Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as none of its passes use image [{1}]", name, image.name)));

            // Exported images must allow whoever reads them to do so
            const Sierra::ImageCommandUsage exportUsage = i == std::to_underlying(*output) ? Sierra::ImageCommandUsage::GraphicsRead : image.exportUsage;
            if (exportUsage != Sierra::ImageCommandUsage::None) imageUsages[i] |= GetExportImageUsage(exportUsage);

            // Images, which are never sampled, written by compute passes, exported, nor leave a single step, need no memory outside of it
            const bool transient = exportUsage == Sierra::ImageCommandUsage::None && !(imageUsages[i] & (Sierra::ImageUsage::Sample | Sierra::ImageUsage::Storage)) && firstSteps[i] == lastSteps[i];
            if (transient) imageUsages[i] |= Sierra::ImageUsage::TransientAttachment;

            // Replace preferred format with one the device supports for the image's usage
            const std::optional<Sierra::ImageFormat> format = createInfo.device.GetSupportedImageFormat(image.format, imageUsages[i]);
            APP_THROW_IF(!format.has_value(), Sierra::UnsupportedFeatureError(SR_FORMAT("Cannot create render graph [{0}], as device [{1}] does not support any format suitable for image [{2}]", name, createInfo.device.GetName(), image.name)));

            images[i] = {
                .name = image.name,
                .format = *format,
                .usage = imageUsages[i],
                .scale = image.scale,
                .clearValue = image.clearValue,
                .exportUsage = exportUsage
            };
        }

        buffers.resize(layout.buffers.size());
        for (size i = 0; i < buffers.size(); i++)
        {
            const RenderGraphLayout::BufferDeclaration& buffer = layout.buffers[i];
            APP_THROW_IF(bufferUsages[i] == Sierra::BufferUsage::Undefined, Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as none of its passes use buffer [{1}]", name, buffer.name)));

            // Exported buffers must allow whoever reads them to do so, which the host can only do with buffers in its own memory
            buffers[i] = {
                .name = buffer.name,
                .usage = bufferUsages[i] | GetExportBufferUsage(buffer.exportUsage),
                .memoryLocation = buffer.exportUsage == Sierra::BufferCommandUsage::HostRead ? Sierra::BufferMemoryLocation::Host : Sierra::BufferMemoryLocation::Device,
                .GetMemorySize = buffer.GetMemorySize,
                .exportUsage = buffer.exportUsage
            };
        }

        // Compile every group of graphics passes into a render pass, and every compute pass on its own, in the order they were added
        passes.resize(layout.passes.size());
        std::vector<bool> writtenImages(images.size(), false);
        std::vector<bool> writtenBuffers(buffers.size(), false);
        for (const std::vector<u32>& passGroup : passGroups)
        {
            if (layout.passes[passGroup.front()].compute) CompileComputePass(layout, passGroup.front(), writtenImages, writtenBuffers);
            else CompileRenderPass(createInfo.device, layout, passGroup, lastSteps, writtenImages, writtenBuffers);
        }

        // Exported images, output included, and exported buffers must be written for whoever reads them
        for (size i = 0; i < images.size(); i++)
        {
            APP_THROW_IF(images[i].exportUsage != Sierra::ImageCommandUsage::None && !writtenImages[i], Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as none of its passes write image [{1}], which it exports", name, images[i].name)));
        }
        for (size i = 0; i < buffers.size(); i++)
        {
            APP_THROW_IF(buffers[i].exportUsage != Sierra::BufferCommandUsage::None && !writtenBuffers[i], Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as none of its passes write buffer [{1}], which it exports", name, buffers[i].name)));
        }
    }

    /* --- POLLING METHODS --- */

    RenderGraphTarget RenderGraph::CreateTarget(const Sierra::Device& device, const Sierra::Dimensions2D dimensions) const
    {
        RenderGraphTarget target = { };
        target.dimensions = dimensions;
        target.imageUsages.resize(images.size(), Sierra::ImageCommandUsage::None);

        // Buffers are only created once the graph executes, as that is when their memory size is known
        target.buffers.resize(buffers.size());
        target.bufferUsages.resize(buffers.size(), Sierra::BufferCommandUsage::None);

        // Create images, sized relative to the target
        target.images.reserve(images.size());
        for (const Image& image : images)
        {
            const Sierra::Dimensions2D imageDimensions = ScaleDimensions(dimensions, image.scale);
            std::unique_ptr<Sierra::Image>& targetImage = target.images.emplace_back();
            const Sierra::DeviceResult result = device.CreateImage({
                .name = SR_FORMAT("{0} Image of {1}", image.name, name),
                .dimensions = { imageDimensions.width, imageDimensions.height },
                .format = image.format,
                .usage = image.usage,
                .memoryLocation = Sierra::ImageMemoryLocation::Device
            }, targetImage);
            APP_THROW_IF(result != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Cannot create target of render graph [{0}], as creation of image [{1}] failed: {2}", name, image.name, Sierra::DeviceResultToString(result))));
        }

        // Create a framebuffer for every render pass, with images in the order of its attachments
        target.framebuffers.reserve(renderPasses.size());
        for (const RenderPass& renderPass : renderPasses)
        {
            std::vector<Sierra::FramebufferAttachment> attachments = { };
            attachments.reserve(renderPass.attachments.size());

            for (const u32 attachment : renderPass.attachments)
            {
                attachments.push_back({ .image = *target.images[attachment], .clearValue = images[attachment].clearValue });
            }

            std::unique_ptr<Sierra::Framebuffer>& framebuffer = target.framebuffers.emplace_back();
            const Sierra::DeviceResult result = device.CreateFramebuffer({
                .name = SR_FORMAT("Framebuffer of {0}", renderPass.name),
                .dimensions = ScaleDimensions(dimensions, renderPass.scale),
                .templateRenderPass = *renderPass.renderPass,
                .attachments = attachments
            }, framebuffer);
            APP_THROW_IF(result != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Cannot create target of render graph [{0}], as creation of framebuffer of render pass [{1}] failed: {2}", name, renderPass.name, Sierra::DeviceResultToString(result))));
        }

        return target;
    }

    void RenderGraph::Execute(const CommandFrame& commandFrame, RenderGraphTarget& target, const RenderGraphExecutionBlackboard& blackboard) const
    {
        APP_THROW_IF(target.images.size() != images.size() || target.buffers.size() != buffers.size() || target.framebuffers.size() != renderPasses.size(), Sierra::InvalidValueError(SR_FORMAT("Cannot execute render graph [{0}], as specified target was not created from it", name)));

        // Grow buffers, which cannot hold what passes need this execution, before any pass uses them
        for (u32 i = 0; i < buffers.size(); i++)
        {
            ReserveBuffer(commandFrame, target, i, buffers[i].GetMemorySize(blackboard));
        }

        Sierra::CommandBuffer& commandBuffer = commandFrame.commandBuffer;
        const RenderGraphPassRecordInfo recordInfo
        {
            .commandBuffer = commandBuffer,
            .target = target,
            .blackboard = blackboard
        };

        for (const Step& step : steps)
        {
            // Move images and buffers to the usage the step expects them in, which must happen outside of render passes
            for (const ImageUse& imageUse : step.imageUses) SynchronizeImage(commandBuffer, target, imageUse.image, imageUse.usage);
            for (const BufferUse& bufferUse : step.bufferUses) SynchronizeBuffer(commandBuffer, target, bufferUse.buffer, bufferUse.usage);

            if (!step.renderPassIndex.has_value())
            {
                passes[step.passes.front()].RecordCallback(recordInfo);
                continue;
            }

            // Record passes, each within its subpass
            commandBuffer.BeginRenderPass(*renderPasses[*step.renderPassIndex].renderPass, *target.framebuffers[*step.renderPassIndex]);
            for (size i = 0; i < step.passes.size(); i++)
            {
                if (i != 0) commandBuffer.BeginNextSubpass();
                passes[step.passes[i]].RecordCallback(recordInfo);
            }
            commandBuffer.EndRenderPass();
        }

        // Leave exported images, output included, and exported buffers in the usage they are read with
        for (u32 i = 0; i < images.size(); i++)
        {
            if (images[i].exportUsage != Sierra::ImageCommandUsage::None) SynchronizeImage(commandBuffer, target, i, images[i].exportUsage);
        }
        for (u32 i = 0; i < buffers.size(); i++)
        {
            if (buffers[i].exportUsage != Sierra::BufferCommandUsage::None) SynchronizeBuffer(commandBuffer, target, i, buffers[i].exportUsage);
        }
    }

    /* --- GETTER METHODS --- */

    u32 RenderGraph::GetSubpass(const RenderGraphPass pass) const
    {
        return passes[std::to_underlying(pass)].subpassIndex;
    }

    const Sierra::RenderPass& RenderGraph::GetRenderPass(const RenderGraphPass pass) const
    {
        const Pass& graphPass = passes[std::to_underlying(pass)];
        APP_THROW_IF(!graphPass.renderPassIndex.has_value(), Sierra::InvalidValueError(SR_FORMAT("Cannot get render pass of pass [{0}] of render graph [{1}], as it is a compute pass", graphPass.name, name)));

        return *renderPasses[*graphPass.renderPassIndex].renderPass;
    }

    /* --- PRIVATE METHODS --- */

    std::vector<u32> RenderGraph::GetPassAttachments(const RenderGraphLayout::PassDeclaration& pass) const
    {
        // A depth image may be both depth-tested and read as an input, but is a single attachment
        std::vector<u32> attachments = pass.outputs;
        if (pass.depth.has_value()) attachments.push_back(*pass.depth);
        for (const u32 input : pass.inputs)
        {
            if (!std::ranges::contains(attachments, input)) attachments.push_back(input);
        }

        return attachments;
    }

    std::vector<RenderGraph::BufferUse> RenderGraph::GetPassBufferUses(const RenderGraphLayout::PassDeclaration& pass)
    {
        const Sierra::BufferCommandUsage readUsage = pass.compute ? Sierra::BufferCommandUsage::ComputeRead : Sierra::BufferCommandUsage::GraphicsRead;

        std::vector<BufferUse> bufferUses = { };
        bufferUses.reserve(pass.indirectBuffers.size() + pass.bufferReads.size() + pass.bufferWrites.size());

        for (const u32 buffer : pass.indirectBuffers) bufferUses.push_back({ .buffer = buffer, .usage = Sierra::BufferCommandUsage::IndirectRead });
        for (const u32 buffer : pass.bufferReads) bufferUses.push_back({ .buffer = buffer, .usage = readUsage });
        for (const u32 buffer : pass.bufferWrites) bufferUses.push_back({ .buffer = buffer, .usage = Sierra::BufferCommandUsage::ComputeWrite });

        return bufferUses;
    }

    std::vector<std::vector<u32>> RenderGraph::GroupPasses(const RenderGraphLayout& layout) const
    {
        std::vector<std::vector<u32>> passGroups;
        std::vector<u32> groupAttachments;
        std::vector<u32> groupSamples;
        std::vector<BufferUse> groupBufferUses;

        for (u32 i = 0; i < layout.passes.size(); i++)
        {
            const RenderGraphLayout::PassDeclaration& pass = layout.passes[i];
            if (pass.compute)
            {
                passGroups.push_back({ i });
                continue;
            }

            const std::vector<u32> attachments = GetPassAttachments(pass);
            APP_THROW_IF(attachments.empty(), Sierra::UnsupportedFeatureError(SR_FORMAT("Cannot create render graph [{0}], as pass [{1}] uses no attachments, and such passes are not supported yet", name, pass.name)));

            // Check if all attachments of the pass share the same size and sampling, as framebuffers require
            const RenderGraphLayout::ImageDeclaration& firstAttachment = layout.images[attachments.front()];
            for (const u32 attachment : attachments)
            {
                const RenderGraphLayout::ImageDeclaration& declaration = layout.images[attachment];
                APP_THROW_IF(declaration.scale != firstAttachment.scale, Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as pass [{1}] uses images [{2}] and [{3}], whose scales differ", name, pass.name, firstAttachment.name, declaration.name)));
            }

            // Check if the pass can join the current render pass, which needs matching sizes and samplings, no image both being its attachment and sampled within it, and every buffer being used in a single way within it
            const std::vector<BufferUse> bufferUses = GetPassBufferUses(pass);
            bool merge = !passGroups.empty() && !layout.passes[passGroups.back().front()].compute;
            if (merge)
            {
                const RenderGraphLayout::ImageDeclaration& groupAttachment = layout.images[groupAttachments.front()];
                merge = groupAttachment.scale == firstAttachment.scale;
                merge = merge && std::ranges::none_of(pass.samples, [&groupAttachments](const u32 sample) -> bool { return std::ranges::contains(groupAttachments, sample); });
                merge = merge && std::ranges::none_of(attachments, [&groupSamples](const u32 attachment) -> bool { return std::ranges::contains(groupSamples, attachment); });
                merge = merge && std::ranges::none_of(bufferUses, [&groupBufferUses](const BufferUse& bufferUse) -> bool
                {
                    return std::ranges::any_of(groupBufferUses, [&bufferUse](const BufferUse& groupBufferUse) -> bool { return groupBufferUse.buffer == bufferUse.buffer && groupBufferUse.usage != bufferUse.usage; });
                });
            }

            // Otherwise, start a new render pass
            if (!merge)
            {
                passGroups.emplace_back();
                groupAttachments.clear();
                groupSamples.clear();
                groupBufferUses.clear();
            }

            passGroups.back().push_back(i);
            groupAttachments.insert(groupAttachments.end(), attachments.begin(), attachments.end());
            groupSamples.insert(groupSamples.end(), pass.samples.begin(), pass.samples.end());
            groupBufferUses.insert(groupBufferUses.end(), bufferUses.begin(), bufferUses.end());
        }

        return passGroups;
    }

    void RenderGraph::CompileRenderPass(const Sierra::Device& device, const RenderGraphLayout& layout, const std::span<const u32> passIndices, const std::span<const u32> lastSteps, std::vector<bool>& writtenImages, const std::vector<bool>& writtenBuffers)
    {
        const u32 stepIndex = static_cast<u32>(steps.size());
        Step& step = steps.emplace_back();

        const u32 renderPassIndex = static_cast<u32>(renderPasses.size());
        RenderPass& renderPass = renderPasses.emplace_back();
        step.renderPassIndex = renderPassIndex;

        std::vector<Sierra::RenderPassAttachment> attachmentDescriptions;
        std::vector<bool> attachmentsWritten;

        // Look up the attachment index of an image, adding it to the render pass on its first use
        const auto GetAttachmentIndex = [&](const u32 image, const bool written, const std::string& passName) -> u32
        {
            if (const auto iterator = std::ranges::find(renderPass.attachments, image); iterator != renderPass.attachments.end())
            {
                const u32 attachmentIndex = static_cast<u32>(std::distance(renderPass.attachments.begin(), iterator));
                attachmentsWritten[attachmentIndex] = attachmentsWritten[attachmentIndex] || written;
                return attachmentIndex;
            }

            const Image& graphImage = images[image];
            APP_THROW_IF(!written && !writtenImages[image], Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as pass [{1}] reads image [{2}] before any pass writes it", name, passName, graphImage.name)));

            // Load contents only if an earlier step wrote them, and store them only if a later one (or whoever the image is exported to) reads them
            const bool loaded = writtenImages[image];
            const bool stored = graphImage.exportUsage != Sierra::ImageCommandUsage::None || lastSteps[image] > stepIndex;

            renderPass.attachments.push_back(image);
            attachmentsWritten.push_back(written);
            attachmentDescriptions.push_back({
                .format = graphImage.format,
                .loadOperation = loaded ? Sierra::RenderPassAttachmentLoadOperation::Load : Sierra::RenderPassAttachmentLoadOperation::Clear,
                .storeOperation = stored ? Sierra::RenderPassAttachmentStoreOperation::Store : Sierra::RenderPassAttachmentStoreOperation::Discard
            });

            return static_cast<u32>(renderPass.attachments.size() - 1);
        };

        std::vector<std::vector<u32>> renderTargets(passIndices.size());
        std::vector<std::vector<u32>> inputs(passIndices.size());
        std::vector<Sierra::SubpassDescription> subpassDescriptions(passIndices.size());

        for (u32 i = 0; i < passIndices.size(); i++)
        {
            const RenderGraphLayout::PassDeclaration& pass = layout.passes[passIndices[i]];

            // Reference images the subpass renders to, depth-tests, and reads
            for (const u32 renderTarget : pass.outputs) renderTargets[i].push_back(GetAttachmentIndex(renderTarget, true, pass.name));
            if (pass.depth.has_value())
            {
                const u32 depthAttachment = GetAttachmentIndex(*pass.depth, pass.writesDepth, pass.name);
                if (pass.writesDepth) renderTargets[i].push_back(depthAttachment);
                else subpassDescriptions[i].depthAttachment = depthAttachment;
            }
            for (const u32 input : pass.inputs) inputs[i].push_back(GetAttachmentIndex(input, false, pass.name));

            subpassDescriptions[i].inputs = inputs[i];
            subpassDescriptions[i].outputs = renderTargets[i];

            // Let later subpasses and steps read what the subpass writes
            for (const u32 renderTarget : pass.outputs) writtenImages[renderTarget] = true;
            if (pass.depth.has_value() && pass.writesDepth) writtenImages[*pass.depth] = true;

            // Point the pass to its subpass
            renderPass.name += renderPass.name.empty() ? pass.name : SR_FORMAT(" + {0}", pass.name);
            step.passes.push_back(passIndices[i]);
            passes[passIndices[i]] = { .name = pass.name, .renderPassIndex = renderPassIndex, .subpassIndex = i, .RecordCallback = pass.RecordCallback };
        }
        renderPass.name = SR_FORMAT("Render Pass [{0}] of {1}", renderPass.name, name);
        renderPass.scale = images[renderPass.attachments.front()].scale;

        // Attachments are expected to be in, and are left in, the usage of their most demanding use within the render pass
        for (u32 i = 0; i < renderPass.attachments.size(); i++)
        {
            const bool depthAttachment = Sierra::IsImageFormatDepth(images[renderPass.attachments[i]].format);
            Sierra::ImageCommandUsage usage = depthAttachment ? Sierra::ImageCommandUsage::DepthRead : Sierra::ImageCommandUsage::GraphicsRead;
            if (attachmentsWritten[i]) usage = depthAttachment ? Sierra::ImageCommandUsage::DepthWrite : Sierra::ImageCommandUsage::ColorWrite;

            step.imageUses.push_back({ .image = renderPass.attachments[i], .usage = usage });
        }

        // Sampled images and buffers must be readable by shaders (and draws) before the render pass begins
        for (const u32 passIndex : passIndices)
        {
            const RenderGraphLayout::PassDeclaration& pass = layout.passes[passIndex];
            for (const u32 sample : pass.samples)
            {
                APP_THROW_IF(!writtenImages[sample], Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as pass [{1}] samples image [{2}] before any pass writes it", name, pass.name, images[sample].name)));
                if (std::ranges::none_of(step.imageUses, [sample](const ImageUse& imageUse) -> bool { return imageUse.image == sample; })) step.imageUses.push_back({ .image = sample, .usage = Sierra::ImageCommandUsage::GraphicsRead });
            }

            for (const BufferUse& bufferUse : GetPassBufferUses(pass))
            {
                APP_THROW_IF(!writtenBuffers[bufferUse.buffer], Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as pass [{1}] reads buffer [{2}] before any pass writes it", name, pass.name, buffers[bufferUse.buffer].name)));
                if (std::ranges::none_of(step.bufferUses, [&bufferUse](const BufferUse& stepBufferUse) -> bool { return stepBufferUse.buffer == bufferUse.buffer; })) step.bufferUses.push_back(bufferUse);
            }
        }

        // Create render pass
        APP_THROW_IF(device.CreateRenderPass({
            .name = renderPass.name,
            .attachments = attachmentDescriptions,
            .subpassDescriptions = subpassDescriptions
        }, renderPass.renderPass) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Could not create render pass [{0}]", renderPass.name)));
    }

    void RenderGraph::CompileComputePass(const RenderGraphLayout& layout, const u32 passIndex, std::vector<bool>& writtenImages, std::vector<bool>& writtenBuffers)
    {
        const RenderGraphLayout::PassDeclaration& pass = layout.passes[passIndex];

        Step& step = steps.emplace_back();
        step.passes.push_back(passIndex);

        for (const u32 image : pass.imageReads)
        {
            APP_THROW_IF(!writtenImages[image], Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as compute pass [{1}] reads image [{2}] before any pass writes it", name, pass.name, images[image].name)));
            step.imageUses.push_back({ .image = image, .usage = Sierra::ImageCommandUsage::ComputeRead });
        }
        for (const u32 image : pass.imageWrites) step.imageUses.push_back({ .image = image, .usage = Sierra::ImageCommandUsage::ComputeWrite });

        for (const BufferUse& bufferUse : GetPassBufferUses(pass))
        {
            APP_THROW_IF(bufferUse.usage != Sierra::BufferCommandUsage::ComputeWrite && !writtenBuffers[bufferUse.buffer], Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as compute pass [{1}] reads buffer [{2}] before any pass writes it", name, pass.name, buffers[bufferUse.buffer].name)));
            step.bufferUses.push_back(bufferUse);
        }

        // Let later steps read what the compute pass writes
        for (const u32 image : pass.imageWrites) writtenImages[image] = true;
        for (const u32 buffer : pass.bufferWrites) writtenBuffers[buffer] = true;

        passes[passIndex] = { .name = pass.name, .RecordCallback = pass.RecordCallback };
    }

    void RenderGraph::ReserveBuffer(const CommandFrame& commandFrame, RenderGraphTarget& target, const u32 buffer, const u64 memorySize) const
    {
        const Buffer& graphBuffer = buffers[buffer];
        APP_THROW_IF(memorySize == 0, Sierra::InvalidValueError(SR_FORMAT("Cannot execute render graph [{0}], as memory size of its buffer [{1}] must be greater than [0]", name, graphBuffer.name)));

        std::unique_ptr<Sierra::Buffer>& targetBuffer = target.buffers[buffer];
        if (targetBuffer != nullptr && targetBuffer->GetMemorySize() >= memorySize) return;

        // Grow at least twofold, so buffers whose memory size keeps rising are not replaced every execution
        std::unique_ptr<Sierra::Buffer> grownBuffer = nullptr;
        const Sierra::DeviceResult result = commandFrame.device.CreateBuffer({
            .name = SR_FORMAT("{0} Buffer of {1}", graphBuffer.name, name),
            .memorySize = targetBuffer != nullptr ? std::max(memorySize, targetBuffer->GetMemorySize() * 2) : memorySize,
            .usage = graphBuffer.usage,
            .memoryLocation = graphBuffer.memoryLocation
        }, grownBuffer);
        APP_THROW_IF(result != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Cannot execute render graph [{0}], as growing its buffer [{1}] to [{2}] bytes failed: {3}", name, graphBuffer.name, memorySize, Sierra::DeviceResultToString(result))));

        // Frames in flight may still be using the old buffer
        if (targetBuffer != nullptr) commandFrame.destructionScheduler.QueueResource(std::move(targetBuffer));

        targetBuffer = std::move(grownBuffer);
        target.bufferUsages[buffer] = Sierra::BufferCommandUsage::None;
    }

    void RenderGraph::SynchronizeImage(Sierra::CommandBuffer& commandBuffer, RenderGraphTarget& target, const u32 image, const Sierra::ImageCommandUsage usage)
    {
        // Skip barriers between equal usages, as render pass dependencies already cover them, unless compute passes write the image one after another
        Sierra::ImageCommandUsage& currentUsage = target.imageUsages[image];
        if (currentUsage == usage && usage != Sierra::ImageCommandUsage::ComputeWrite) return;

        commandBuffer.SynchronizeImageUsage(*target.images[image], { .previousUsage = currentUsage, .nextUsage = usage });
        currentUsage = usage;
    }

    void RenderGraph::SynchronizeBuffer(Sierra::CommandBuffer& commandBuffer, RenderGraphTarget& target, const u32 buffer, const Sierra::BufferCommandUsage usage)
    {
        // Reads of equal usage need no barrier between one another, unlike compute passes writing the buffer one after another
        Sierra::BufferCommandUsage& currentUsage = target.bufferUsages[buffer];
        if (currentUsage == usage && usage != Sierra::BufferCommandUsage::ComputeWrite) return;

        const Sierra::Buffer& targetBuffer = *target.buffers[buffer];
        commandBuffer.SynchronizeBufferUsage(targetBuffer, { .previousUsage = currentUsage, .nextUsage = usage, .memorySize = targetBuffer.GetMemorySize() });
        currentUsage = usage;
    }

}
