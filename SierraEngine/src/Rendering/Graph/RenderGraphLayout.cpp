//
// Created by Nikolay Kanchevski on 12.2.26.
//

#include "RenderGraphLayout.h"

namespace SierraEngine
{

    /* --- POLLING METHODS --- */

    RenderGraphImage RenderGraphLayout::AddImage(const RenderGraphImageAddInfo& addInfo)
    {
        APP_THROW_IF(addInfo.format == Sierra::ImageFormat::Undefined, Sierra::InvalidValueError(SR_FORMAT("Cannot add render graph image [{0}], as its format must not be [ImageFormat::Undefined]", addInfo.name)));
        APP_THROW_IF(addInfo.scale <= 0.0f, Sierra::InvalidValueError(SR_FORMAT("Cannot add render graph image [{0}], as its scale must be greater than [0]", addInfo.name)));

        // Only record the image, as it gets created per render target once the graph is compiled
        images.push_back({
            .name = std::string(addInfo.name),
            .format = addInfo.format,
            .scale = addInfo.scale,
            .clearValue = addInfo.clearValue
        });

        return RenderGraphImage(static_cast<u32>(images.size() - 1));
    }

    RenderGraphBuffer RenderGraphLayout::AddBuffer(const RenderGraphBufferAddInfo& addInfo)
    {
        APP_THROW_IF(addInfo.GetMemorySize == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot add render graph buffer [{0}], as its memory size callback must not be empty", addInfo.name)));

        // Only record the buffer, as it gets created per render target once the graph executes, which is when its memory size is known
        buffers.push_back({
            .name = std::string(addInfo.name),
            .GetMemorySize = addInfo.GetMemorySize
        });

        return RenderGraphBuffer(static_cast<u32>(buffers.size() - 1));
    }

    RenderGraphPass RenderGraphLayout::AddPass(const RenderGraphPassAddInfo& addInfo)
    {
        PassDeclaration pass = { .name = std::string(addInfo.name), .RecordCallback = addInfo.RecordCallback };

        // Validate depth image
        if (addInfo.depth.has_value())
        {
            const std::string* const imageName = FindImageName(addInfo.depth->image);
            APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot use depth of image [{0}] in render graph pass [{1}], as it does not exist", std::to_underlying(addInfo.depth->image), pass.name)));
            APP_THROW_IF(!Sierra::IsImageFormatDepth(images[std::to_underlying(addInfo.depth->image)].format), Sierra::InvalidValueError(SR_FORMAT("Cannot use depth of image [{0}] in render graph pass [{1}], as it is not of a depth format", *imageName, pass.name)));

            pass.depth = std::to_underlying(addInfo.depth->image);
            pass.writesDepth = addInfo.depth->writes;
        }

        // Validate render targets
        for (const RenderGraphImage image : addInfo.outputs)
        {
            const std::string* const imageName = FindImageName(image);
            APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot write image [{0}] in render graph pass [{1}], as it does not exist", std::to_underlying(image), pass.name)));
            APP_THROW_IF(Sierra::IsImageFormatDepth(images[std::to_underlying(image)].format), Sierra::InvalidValueError(SR_FORMAT("Cannot write image [{0}] in render graph pass [{1}], as it is of a depth format, so it must be the depth image of the pass instead", *imageName, pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.outputs, std::to_underlying(image)), Sierra::InvalidValueError(SR_FORMAT("Cannot write image [{0}] in render graph pass [{1}], as it is already a render target of the pass", *imageName, pass.name)));

            pass.outputs.push_back(std::to_underlying(image));
        }

        // Validate inputs
        for (const RenderGraphImage image : addInfo.inputs)
        {
            const std::string* const imageName = FindImageName(image);
            APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot read input [{0}] in render graph pass [{1}], as it does not exist", std::to_underlying(image), pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.outputs, std::to_underlying(image)) || (pass.writesDepth && pass.depth == std::to_underlying(image)), Sierra::InvalidValueError(SR_FORMAT("Cannot read input [{0}] in render graph pass [{1}], as the pass also writes it", *imageName, pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.inputs, std::to_underlying(image)), Sierra::InvalidValueError(SR_FORMAT("Cannot read input [{0}] in render graph pass [{1}], as it is already an input of the pass", *imageName, pass.name)));

            pass.inputs.push_back(std::to_underlying(image));
        }

        // Validate sampled images
        for (const RenderGraphImage image : addInfo.samples)
        {
            const std::string* const imageName = FindImageName(image);
            APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot sample image [{0}] in render graph pass [{1}], as it does not exist", std::to_underlying(image), pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.outputs, std::to_underlying(image)) || pass.depth == std::to_underlying(image) || std::ranges::contains(pass.inputs, std::to_underlying(image)), Sierra::InvalidValueError(SR_FORMAT("Cannot sample image [{0}] in render graph pass [{1}], as it is an attachment of the pass", *imageName, pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.samples, std::to_underlying(image)), Sierra::InvalidValueError(SR_FORMAT("Cannot sample image [{0}] in render graph pass [{1}], as the pass already samples it", *imageName, pass.name)));

            pass.samples.push_back(std::to_underlying(image));
        }

        // Validate indirect buffers
        for (const RenderGraphBuffer buffer : addInfo.indirectBuffers)
        {
            const std::string* const bufferName = FindBufferName(buffer);
            APP_THROW_IF(bufferName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot draw indirectly from buffer [{0}] in render graph pass [{1}], as it does not exist", std::to_underlying(buffer), pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.indirectBuffers, std::to_underlying(buffer)), Sierra::InvalidValueError(SR_FORMAT("Cannot draw indirectly from buffer [{0}] in render graph pass [{1}], as the pass already does so", *bufferName, pass.name)));

            pass.indirectBuffers.push_back(std::to_underlying(buffer));
        }

        // Validate read buffers
        for (const RenderGraphBuffer buffer : addInfo.bufferReads)
        {
            const std::string* const bufferName = FindBufferName(buffer);
            APP_THROW_IF(bufferName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot read buffer [{0}] in render graph pass [{1}], as it does not exist", std::to_underlying(buffer), pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.indirectBuffers, std::to_underlying(buffer)), Sierra::InvalidValueError(SR_FORMAT("Cannot read buffer [{0}] in render graph pass [{1}], as the pass also draws indirectly from it", *bufferName, pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.bufferReads, std::to_underlying(buffer)), Sierra::InvalidValueError(SR_FORMAT("Cannot read buffer [{0}] in render graph pass [{1}], as the pass already reads it", *bufferName, pass.name)));

            pass.bufferReads.push_back(std::to_underlying(buffer));
        }

        passes.push_back(std::move(pass));
        return RenderGraphPass(static_cast<u32>(passes.size() - 1));
    }

    RenderGraphPass RenderGraphLayout::AddComputePass(const RenderGraphComputePassAddInfo& addInfo)
    {
        PassDeclaration pass = { .name = std::string(addInfo.name), .compute = true, .RecordCallback = addInfo.RecordCallback };

        // Validate written buffers
        for (const RenderGraphBuffer buffer : addInfo.bufferWrites)
        {
            const std::string* const bufferName = FindBufferName(buffer);
            APP_THROW_IF(bufferName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot write buffer [{0}] in render graph compute pass [{1}], as it does not exist", std::to_underlying(buffer), pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.bufferWrites, std::to_underlying(buffer)), Sierra::InvalidValueError(SR_FORMAT("Cannot write buffer [{0}] in render graph compute pass [{1}], as the pass already writes it", *bufferName, pass.name)));

            pass.bufferWrites.push_back(std::to_underlying(buffer));
        }

        // Validate read buffers
        for (const RenderGraphBuffer buffer : addInfo.bufferReads)
        {
            const std::string* const bufferName = FindBufferName(buffer);
            APP_THROW_IF(bufferName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot read buffer [{0}] in render graph compute pass [{1}], as it does not exist", std::to_underlying(buffer), pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.bufferWrites, std::to_underlying(buffer)), Sierra::InvalidValueError(SR_FORMAT("Cannot read buffer [{0}] in render graph compute pass [{1}], as the pass also writes it", *bufferName, pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.bufferReads, std::to_underlying(buffer)), Sierra::InvalidValueError(SR_FORMAT("Cannot read buffer [{0}] in render graph compute pass [{1}], as the pass already reads it", *bufferName, pass.name)));

            pass.bufferReads.push_back(std::to_underlying(buffer));
        }

        // Validate written images
        for (const RenderGraphImage image : addInfo.imageWrites)
        {
            const std::string* const imageName = FindImageName(image);
            APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot write image [{0}] in render graph compute pass [{1}], as it does not exist", std::to_underlying(image), pass.name)));
            APP_THROW_IF(Sierra::IsImageFormatDepth(images[std::to_underlying(image)].format), Sierra::InvalidValueError(SR_FORMAT("Cannot write image [{0}] in render graph compute pass [{1}], as it is of a depth format, which compute shaders cannot write", *imageName, pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.imageWrites, std::to_underlying(image)), Sierra::InvalidValueError(SR_FORMAT("Cannot write image [{0}] in render graph compute pass [{1}], as the pass already writes it", *imageName, pass.name)));

            pass.imageWrites.push_back(std::to_underlying(image));
        }

        // Validate read images
        for (const RenderGraphImage image : addInfo.imageReads)
        {
            const std::string* const imageName = FindImageName(image);
            APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot read image [{0}] in render graph compute pass [{1}], as it does not exist", std::to_underlying(image), pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.imageWrites, std::to_underlying(image)), Sierra::InvalidValueError(SR_FORMAT("Cannot read image [{0}] in render graph compute pass [{1}], as the pass also writes it", *imageName, pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.imageReads, std::to_underlying(image)), Sierra::InvalidValueError(SR_FORMAT("Cannot read image [{0}] in render graph compute pass [{1}], as the pass already reads it", *imageName, pass.name)));

            pass.imageReads.push_back(std::to_underlying(image));
        }

        passes.push_back(std::move(pass));
        return RenderGraphPass(static_cast<u32>(passes.size() - 1));
    }

    void RenderGraphLayout::SetOutput(const RenderGraphImage image)
    {
        APP_THROW_IF(FindImageName(image) == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot set output of render graph to image [{0}], as it does not exist", std::to_underlying(image))));

        output = image;
    }

    void RenderGraphLayout::ExportImage(const RenderGraphImage image, const Sierra::ImageCommandUsage usage)
    {
        const std::string* const imageName = FindImageName(image);
        APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot export render graph image [{0}], as it does not exist", std::to_underlying(image))));
        APP_THROW_IF(usage != Sierra::ImageCommandUsage::DeviceRead && usage != Sierra::ImageCommandUsage::GraphicsRead, Sierra::InvalidValueError(SR_FORMAT("Cannot export render graph image [{0}], as its usage must be either [ImageCommandUsage::DeviceRead] or [ImageCommandUsage::GraphicsRead]", *imageName)));

        // Image is left in a single usage once the graph executes, so everyone reading it must agree on it
        ImageDeclaration& declaration = images[std::to_underlying(image)];
        APP_THROW_IF(declaration.exportUsage != Sierra::ImageCommandUsage::None && declaration.exportUsage != usage, Sierra::InvalidValueError(SR_FORMAT("Cannot export render graph image [{0}], as it is already exported with a different usage", *imageName)));

        declaration.exportUsage = usage;
    }

    void RenderGraphLayout::ExportBuffer(const RenderGraphBuffer buffer, const Sierra::BufferCommandUsage usage)
    {
        const std::string* const bufferName = FindBufferName(buffer);
        APP_THROW_IF(bufferName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot export render graph buffer [{0}], as it does not exist", std::to_underlying(buffer))));
        APP_THROW_IF(usage != Sierra::BufferCommandUsage::DeviceRead && usage != Sierra::BufferCommandUsage::GraphicsRead && usage != Sierra::BufferCommandUsage::ComputeRead && usage != Sierra::BufferCommandUsage::HostRead, Sierra::InvalidValueError(SR_FORMAT("Cannot export render graph buffer [{0}], as its usage must be either [BufferCommandUsage::DeviceRead], [BufferCommandUsage::GraphicsRead], [BufferCommandUsage::ComputeRead] or [BufferCommandUsage::HostRead]", *bufferName)));

        // Buffer is left in a single usage once the graph executes, so everyone reading it must agree on it
        BufferDeclaration& declaration = buffers[std::to_underlying(buffer)];
        APP_THROW_IF(declaration.exportUsage != Sierra::BufferCommandUsage::None && declaration.exportUsage != usage, Sierra::InvalidValueError(SR_FORMAT("Cannot export render graph buffer [{0}], as it is already exported with a different usage", *bufferName)));

        declaration.exportUsage = usage;
    }

    /* --- PRIVATE METHODS --- */

    const std::string* RenderGraphLayout::FindImageName(const RenderGraphImage image) const
    {
        return std::to_underlying(image) < images.size() ? &images[std::to_underlying(image)].name : nullptr;
    }

    const std::string* RenderGraphLayout::FindBufferName(const RenderGraphBuffer buffer) const
    {
        return std::to_underlying(buffer) < buffers.size() ? &buffers[std::to_underlying(buffer)].name : nullptr;
    }

}
