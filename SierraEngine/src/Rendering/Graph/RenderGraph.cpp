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
                case Sierra::ImageCommandUsage::MemoryRead:       return Sierra::ImageUsage::SourceMemory;
                case Sierra::ImageCommandUsage::GraphicsRead:     return Sierra::ImageUsage::Sample;
                default:                                          break;
            }

            return Sierra::ImageUsage::Undefined;
        }
    }

    /* --- CONSTRUCTORS --- */

    RenderGraph::RenderGraph(const RenderGraphCreateInfo& createInfo)
        : name(createInfo.name), output(createInfo.layout.GetOutput())
    {
        const RenderGraphLayout& layout = createInfo.layout;

        APP_THROW_IF(layout.passes.empty(), Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as it has no passes", name)));
        APP_THROW_IF(!output.has_value(), Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as its output image has not been set", name)));

        // Merge consecutive passes, which then become subpasses of a shared render pass
        const std::vector<std::vector<u32>> passGroups = GroupPasses(layout);

        // Find out how every image is used, and which render passes use it
        std::vector<Sierra::ImageUsage> imageUsages(layout.images.size(), Sierra::ImageUsage::Undefined);
        std::vector<u32> firstRenderPasses(layout.images.size(), std::numeric_limits<u32>::max());
        std::vector<u32> lastRenderPasses(layout.images.size(), 0);
        std::vector<u32> passCounts(layout.images.size(), 0);
        for (u32 i = 0; i < passGroups.size(); i++)
        {
            for (const u32 passIndex : passGroups[i])
            {
                const RenderGraphLayout::PassDeclaration& pass = layout.passes[passIndex];

                std::vector<u32> passImages = GetPassAttachments(pass);
                passImages.insert(passImages.end(), pass.samples.begin(), pass.samples.end());
                for (const u32 image : passImages)
                {
                    firstRenderPasses[image] = std::min(firstRenderPasses[image], i);
                    lastRenderPasses[image] = std::max(lastRenderPasses[image], i);
                    passCounts[image]++;
                }

                for (const u32 input : pass.inputs)
                    imageUsages[input] |= Sierra::ImageUsage::InputAttachment;

                if (pass.depth.has_value()) imageUsages[*pass.depth] |= Sierra::ImageUsage::DepthAttachment;
                for (const u32 sample : pass.samples) imageUsages[sample] |= Sierra::ImageUsage::Sample;

                for (const u32 target : pass.outputs)
                    imageUsages[target] |= Sierra::ImageUsage::ColorAttachment;
            }
        }
        // Output is exported to whoever samples it once the graph executes
        const RenderGraphLayout::ImageDeclaration& outputDeclaration = layout.images[output->GetValue()];
        APP_THROW_IF(outputDeclaration.exportUsage != Sierra::ImageCommandUsage::None && outputDeclaration.exportUsage != Sierra::ImageCommandUsage::GraphicsRead, Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as its output image [{1}] is exported with a usage other than [ImageCommandUsage::GraphicsRead], which outputs are sampled with", name, outputDeclaration.name)));

        // Metal encodes every subpass on its own, so its memoryless images cannot outlive a single pass
        const bool transientImagesSpanSubpasses = createInfo.device.GetBackendType() != Sierra::RenderingBackendType::Metal; // TODO: Change once Metal transient attachments are figured out, so it is platform-independent

        images.resize(layout.images.size());
        for (size i = 0; i < images.size(); i++)
        {
            const RenderGraphLayout::ImageDeclaration& image = layout.images[i];
            APP_THROW_IF(imageUsages[i] == Sierra::ImageUsage::Undefined, Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as none of its passes use image [{1}]", name, image.name)));

            // Exported images must allow whoever reads them to do so
            const Sierra::ImageCommandUsage exportUsage = i == output->GetValue() ? Sierra::ImageCommandUsage::GraphicsRead : image.exportUsage;
            if (exportUsage != Sierra::ImageCommandUsage::None) imageUsages[i] |= GetExportImageUsage(exportUsage);

            // Images, which are never sampled, exported, nor leave a single render pass, need no memory outside of it
            const bool transient = exportUsage == Sierra::ImageCommandUsage::None && !(imageUsages[i] & Sierra::ImageUsage::Sample) && firstRenderPasses[i] == lastRenderPasses[i] && (transientImagesSpanSubpasses || passCounts[i] == 1);
            if (transient)
            {
                imageUsages[i] |= Sierra::ImageUsage::TransientAttachment;
            }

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

        // Compile every group of passes into a render pass
        passes.resize(layout.passes.size());
        std::vector<bool> writtenImages(images.size(), false);
        for (const std::vector<u32>& passGroup : passGroups)
        {
            CompileRenderPass(createInfo.device, layout, passGroup, lastRenderPasses, writtenImages);
        }

        // Exported images, output included, must be written for whoever reads them
        for (size i = 0; i < images.size(); i++)
        {
            APP_THROW_IF(images[i].exportUsage != Sierra::ImageCommandUsage::None && !writtenImages[i], Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as none of its passes write image [{1}], which it exports", name, images[i].name)));
        }
    }

    /* --- POLLING METHODS --- */

    RenderGraphTarget RenderGraph::CreateTarget(const Sierra::Device& device, const Sierra::Dimensions2D dimensions) const
    {
        RenderGraphTarget target = { };
        target.imageUsages.resize(images.size(), Sierra::ImageCommandUsage::None);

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

    void RenderGraph::Execute(Sierra::CommandBuffer& commandBuffer, RenderGraphTarget& target, const RenderGraphExecutionBlackboard& blackboard) const
    {
        APP_THROW_IF(target.images.size() != images.size() || target.framebuffers.size() != renderPasses.size(), Sierra::InvalidValueError(SR_FORMAT("Cannot execute render graph [{0}], as specified target was not created from it", name)));

        for (size i = 0; i < renderPasses.size(); i++)
        {
            const RenderPass& renderPass = renderPasses[i];

            // Move images to the usage the render pass expects them in
            for (const ImageUse& imageUse : renderPass.imageUses)
            {
                SynchronizeImage(commandBuffer, target, imageUse.image, imageUse.usage);
            }

            // Record passes, each within its subpass
            const Sierra::Framebuffer& framebuffer = *target.framebuffers[i];
            commandBuffer.BeginRenderPass(*renderPass.renderPass, framebuffer);
            for (size j = 0; j < renderPass.passes.size(); j++)
            {
                if (j != 0) commandBuffer.BeginNextSubpass();
                passes[renderPass.passes[j]].RecordCallback({
                    .commandBuffer = commandBuffer,
                    .target = target,
                    .blackboard = blackboard
                });
            }
            commandBuffer.EndRenderPass();
        }

        // Leave exported images, output included, in the usage they are read with
        for (u32 i = 0; i < images.size(); i++)
        {
            if (images[i].exportUsage != Sierra::ImageCommandUsage::None) SynchronizeImage(commandBuffer, target, i, images[i].exportUsage);
        }
    }

    /* --- GETTER METHODS --- */

    u32 RenderGraph::GetSubpass(const RenderGraphPass pass) const
    {
        return passes[pass.GetValue()].subpassIndex;
    }

    const Sierra::RenderPass& RenderGraph::GetRenderPass(const RenderGraphPass pass) const
    {
        return *renderPasses[passes[pass.GetValue()].renderPassIndex].renderPass;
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

    std::vector<std::vector<u32>> RenderGraph::GroupPasses(const RenderGraphLayout& layout) const
    {
        std::vector<std::vector<u32>> passGroups;
        std::vector<u32> groupAttachments;
        std::vector<u32> groupSamples;

        for (u32 i = 0; i < layout.passes.size(); i++)
        {
            const RenderGraphLayout::PassDeclaration& pass = layout.passes[i];
            const std::vector<u32> attachments = GetPassAttachments(pass);
            APP_THROW_IF(attachments.empty(), Sierra::UnsupportedFeatureError(SR_FORMAT("Cannot create render graph [{0}], as pass [{1}] uses no attachments, and such passes are not supported yet", name, pass.name)));

            // Check if all attachments of the pass share the same size and sampling, as framebuffers require
            const RenderGraphLayout::ImageDeclaration& firstAttachment = layout.images[attachments.front()];
            for (const u32 attachment : attachments)
            {
                const RenderGraphLayout::ImageDeclaration& declaration = layout.images[attachment];
                APP_THROW_IF(declaration.scale != firstAttachment.scale, Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as pass [{1}] uses images [{2}] and [{3}], whose scales differ", name, pass.name, firstAttachment.name, declaration.name)));
            }

            // Check if the pass can join the current render pass, which needs matching sizes and samplings, and no image both being its attachment and sampled within it
            bool merge = !passGroups.empty();
            if (merge)
            {
                const RenderGraphLayout::ImageDeclaration& groupAttachment = layout.images[groupAttachments.front()];
                merge = groupAttachment.scale == firstAttachment.scale;
                merge = merge && std::ranges::none_of(pass.samples, [&groupAttachments](const u32 sample) -> bool { return std::ranges::contains(groupAttachments, sample); });
                merge = merge && std::ranges::none_of(attachments, [&groupSamples](const u32 attachment) -> bool { return std::ranges::contains(groupSamples, attachment); });
            }

            // Otherwise, start a new render pass
            if (!merge)
            {
                passGroups.emplace_back();
                groupAttachments.clear();
                groupSamples.clear();
            }

            passGroups.back().push_back(i);
            groupAttachments.insert(groupAttachments.end(), attachments.begin(), attachments.end());
            groupSamples.insert(groupSamples.end(), pass.samples.begin(), pass.samples.end());
        }

        return passGroups;
    }

    void RenderGraph::CompileRenderPass(const Sierra::Device& device, const RenderGraphLayout& layout, const std::span<const u32> passIndices, const std::span<const u32> lastRenderPasses, std::vector<bool>& writtenImages)
    {
        const u32 renderPassIndex = static_cast<u32>(renderPasses.size());
        RenderPass& renderPass = renderPasses.emplace_back();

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

            // Load contents only if an earlier render pass wrote them, and store them only if a later one (or whoever the image is exported to) reads them
            const bool loaded = writtenImages[image];
            const bool stored = graphImage.exportUsage != Sierra::ImageCommandUsage::None || lastRenderPasses[image] > renderPassIndex;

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

            // Let later subpasses and render passes read what the subpass writes
            for (const u32 renderTarget : pass.outputs) writtenImages[renderTarget] = true;
            if (pass.depth.has_value() && pass.writesDepth) writtenImages[*pass.depth] = true;

            // Point the pass to its subpass
            renderPass.name += renderPass.name.empty() ? pass.name : SR_FORMAT(" + {0}", pass.name);
            renderPass.passes.push_back(passIndices[i]);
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

            renderPass.imageUses.push_back({ .image = renderPass.attachments[i], .usage = usage });
        }

        // Sampled images must be readable by shaders before the render pass begins
        for (const u32 passIndex : passIndices)
        {
            const RenderGraphLayout::PassDeclaration& pass = layout.passes[passIndex];
            for (const u32 sample : pass.samples)
            {
                APP_THROW_IF(!writtenImages[sample], Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph [{0}], as pass [{1}] samples image [{2}] before any pass writes it", name, pass.name, images[sample].name)));
                if (std::ranges::none_of(renderPass.imageUses, [sample](const ImageUse& imageUse) -> bool { return imageUse.image == sample; })) renderPass.imageUses.push_back({ .image = sample, .usage = Sierra::ImageCommandUsage::GraphicsRead });
            }
        }

        // Create render pass
        APP_THROW_IF(device.CreateRenderPass({
            .name = renderPass.name,
            .attachments = attachmentDescriptions,
            .subpassDescriptions = subpassDescriptions
        }, renderPass.renderPass) != Sierra::DeviceResult::Success, Sierra::InvalidOperationError(SR_FORMAT("Could not create render pass [{0}]", renderPass.name)));
    }

    void RenderGraph::SynchronizeImage(Sierra::CommandBuffer& commandBuffer, RenderGraphTarget& target, const u32 image, const Sierra::ImageCommandUsage usage)
    {
        // Skip barriers between equal usages, as render pass dependencies already cover them
        Sierra::ImageCommandUsage& currentUsage = target.imageUsages[image];
        if (currentUsage == usage) return;

        commandBuffer.SynchronizeImageUsage(*target.images[image], { .previousUsage = currentUsage, .nextUsage = usage });
        currentUsage = usage;
    }

}
