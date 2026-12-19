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

    RenderGraphPass RenderGraphLayout::AddPass(const RenderGraphPassAddInfo& addInfo)
    {
        PassDeclaration pass = { .name = std::string(addInfo.name), .RecordCallback = addInfo.RecordCallback };

        // Validate depth image
        if (addInfo.depth.has_value())
        {
            const std::string* const imageName = FindImageName(addInfo.depth->image);
            APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot use depth of image [{0}] in render graph pass [{1}], as it does not exist", addInfo.depth->image.GetValue(), pass.name)));
            APP_THROW_IF(!Sierra::IsImageFormatDepth(images[addInfo.depth->image.GetValue()].format), Sierra::InvalidValueError(SR_FORMAT("Cannot use depth of image [{0}] in render graph pass [{1}], as it is not of a depth format", *imageName, pass.name)));

            pass.depth = addInfo.depth->image.GetValue();
            pass.writesDepth = addInfo.depth->writes;
        }

        // Validate render targets
        for (const RenderGraphImage image : addInfo.outputs)
        {
            const std::string* const imageName = FindImageName(image);
            APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot write image [{0}] in render graph pass [{1}], as it does not exist", image.GetValue(), pass.name)));
            APP_THROW_IF(Sierra::IsImageFormatDepth(images[image.GetValue()].format), Sierra::InvalidValueError(SR_FORMAT("Cannot write image [{0}] in render graph pass [{1}], as it is of a depth format, so it must be the depth image of the pass instead", *imageName, pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.outputs, image.GetValue()), Sierra::InvalidValueError(SR_FORMAT("Cannot write image [{0}] in render graph pass [{1}], as it is already a render target of the pass", *imageName, pass.name)));

            pass.outputs.push_back(image.GetValue());
        }

        // Validate inputs
        for (const RenderGraphImage image : addInfo.inputs)
        {
            const std::string* const imageName = FindImageName(image);
            APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot read input [{0}] in render graph pass [{1}], as it does not exist", image.GetValue(), pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.outputs, image.GetValue()) || (pass.writesDepth && pass.depth == image.GetValue()), Sierra::InvalidValueError(SR_FORMAT("Cannot read input [{0}] in render graph pass [{1}], as the pass also writes it", *imageName, pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.inputs, image.GetValue()), Sierra::InvalidValueError(SR_FORMAT("Cannot read input [{0}] in render graph pass [{1}], as it is already an input of the pass", *imageName, pass.name)));

            pass.inputs.push_back(image.GetValue());
        }

        // Validate sampled images
        for (const RenderGraphImage image : addInfo.samples)
        {
            const std::string* const imageName = FindImageName(image);
            APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot sample image [{0}] in render graph pass [{1}], as it does not exist", image.GetValue(), pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.outputs, image.GetValue()) || pass.depth == image.GetValue() || std::ranges::contains(pass.inputs, image.GetValue()), Sierra::InvalidValueError(SR_FORMAT("Cannot sample image [{0}] in render graph pass [{1}], as it is an attachment of the pass", *imageName, pass.name)));
            APP_THROW_IF(std::ranges::contains(pass.samples, image.GetValue()), Sierra::InvalidValueError(SR_FORMAT("Cannot sample image [{0}] in render graph pass [{1}], as the pass already samples it", *imageName, pass.name)));

            pass.samples.push_back(image.GetValue());
        }

        passes.push_back(std::move(pass));
        return RenderGraphPass(static_cast<u32>(passes.size() - 1));
    }

    void RenderGraphLayout::SetOutput(const RenderGraphImage image)
    {
        APP_THROW_IF(FindImageName(image) == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot set output of render graph to image [{0}], as it does not exist", image.GetValue())));

        output = image;
    }

    void RenderGraphLayout::ExportImage(const RenderGraphImage image, const Sierra::ImageCommandUsage usage)
    {
        const std::string* const imageName = FindImageName(image);
        APP_THROW_IF(imageName == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot export render graph image [{0}], as it does not exist", image.GetValue())));
        APP_THROW_IF(usage != Sierra::ImageCommandUsage::DeviceRead && usage != Sierra::ImageCommandUsage::GraphicsRead, Sierra::InvalidValueError(SR_FORMAT("Cannot export render graph image [{0}], as its usage must be either [ImageCommandUsage::DeviceRead] or [ImageCommandUsage::GraphicsRead]", *imageName)));

        // Image is left in a single usage once the graph executes, so everyone reading it must agree on it
        ImageDeclaration& declaration = images[image.GetValue()];
        APP_THROW_IF(declaration.exportUsage != Sierra::ImageCommandUsage::None && declaration.exportUsage != usage, Sierra::InvalidValueError(SR_FORMAT("Cannot export render graph image [{0}], as it is already exported with a different usage", *imageName)));

        declaration.exportUsage = usage;
    }

    /* --- PRIVATE METHODS --- */

    const std::string* RenderGraphLayout::FindImageName(const RenderGraphImage image) const
    {
        return image.GetValue() < images.size() ? &images[image.GetValue()].name : nullptr;
    }

}
