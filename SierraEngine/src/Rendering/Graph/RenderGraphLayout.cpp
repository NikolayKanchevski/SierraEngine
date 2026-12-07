//
// Created by Nikolay Kanchevski on 12.2.26.
//

#include "RenderGraphLayout.h"

namespace SierraEngine
{

    namespace
    {
        [[nodiscard]] bool Contains(const std::span<const uint32> values, const uint32 value) noexcept
        {
            return std::ranges::find(values, value) != values.end();
        }
    }

    /* --- POLLING METHODS --- */

    RenderGraphImage RenderGraphLayout::AddImage(const RenderGraphImageAddInfo& addInfo)
    {
        APP_THROW_IF(addInfo.name.empty(), Sierra::InvalidValueError("Cannot create render graph image, as specified name must not be empty"));
        APP_THROW_IF(addInfo.format == Sierra::ImageFormat::Undefined, Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph image [{0}], as specified format must not be [ImageFormat::Undefined]", addInfo.name)));
        APP_THROW_IF(addInfo.scale <= 0.0f, Sierra::InvalidValueError(SR_FORMAT("Cannot create render graph image [{0}], as specified scale must be greater than [0]", addInfo.name)));

        // Only record the image, as it gets created per render target once the graph is compiled
        images.push_back({
            .name = std::string(addInfo.name),
            .format = addInfo.format,
            .scale = addInfo.scale,
            .clearValue = addInfo.clearValue
        });

        return RenderGraphImage(static_cast<uint32>(images.size() - 1));
    }

    RenderGraphPass RenderGraphLayout::AddPass(const RenderGraphPassAddInfo& addInfo)
    {
        APP_THROW_IF(addInfo.name.empty(), Sierra::InvalidValueError("Cannot add render graph pass, as specified name must not be empty"));
        APP_THROW_IF(addInfo.RecordCallback == nullptr, Sierra::InvalidValueError(SR_FORMAT("Cannot add render graph pass [{0}], as specified record callback must not be null", addInfo.name)));
        PassDeclaration pass = { .name = std::string(addInfo.name), .RecordCallback = addInfo.RecordCallback };

        // Validate depth image
        if (addInfo.depth.has_value())
        {
            const std::string& imageName = GetImageName(addInfo.depth->image, "use depth of");
            APP_THROW_IF(!Sierra::IsImageFormatDepth(images[addInfo.depth->image.GetValue()].format), Sierra::InvalidValueError(SR_FORMAT("Cannot use depth of image [{0}] in render graph pass [{1}], as it is not of a depth format", imageName, pass.name)));

            pass.depth = addInfo.depth->image.GetValue();
            pass.writesDepth = addInfo.depth->writes;
        }

        // Validate render targets
        for (const RenderGraphImage image : addInfo.outputs)
        {
            const std::string& imageName = GetImageName(image, "write");
            APP_THROW_IF(Sierra::IsImageFormatDepth(images[image.GetValue()].format), Sierra::InvalidValueError(SR_FORMAT("Cannot write image [{0}] in render graph pass [{1}], as it is of a depth format, so it must be the depth image of the pass instead", imageName, pass.name)));
            APP_THROW_IF(Contains(pass.outputs, image.GetValue()), Sierra::InvalidValueError(SR_FORMAT("Cannot write image [{0}] in render graph pass [{1}], as it is already a render target of the pass", imageName, pass.name)));

            pass.outputs.push_back(image.GetValue());
        }

        // Validate inputs
        for (const RenderGraphImage image : addInfo.inputs)
        {
            const std::string& imageName = GetImageName(image, "read input");
            const bool written = Contains(pass.outputs, image.GetValue()) || (pass.writesDepth && pass.depth == image.GetValue());
            APP_THROW_IF(written, Sierra::InvalidValueError(SR_FORMAT("Cannot read input [{0}] in render graph pass [{1}], as the pass also writes it", imageName, pass.name)));
            APP_THROW_IF(Contains(pass.inputs, image.GetValue()), Sierra::InvalidValueError(SR_FORMAT("Cannot read input [{0}] in render graph pass [{1}], as it is already an input of the pass", imageName, pass.name)));

            pass.inputs.push_back(image.GetValue());
        }

        // Validate sampled images
        for (const RenderGraphImage image : addInfo.samples)
        {
            const std::string& imageName = GetImageName(image, "sample");
            const bool attachment = Contains(pass.outputs, image.GetValue()) || pass.depth == image.GetValue() || Contains(pass.inputs, image.GetValue());
            APP_THROW_IF(attachment, Sierra::InvalidValueError(SR_FORMAT("Cannot sample image [{0}] in render graph pass [{1}], as it is an attachment of the pass", imageName, pass.name)));
            APP_THROW_IF(Contains(pass.samples, image.GetValue()), Sierra::InvalidValueError(SR_FORMAT("Cannot sample image [{0}] in render graph pass [{1}], as the pass already samples it", imageName, pass.name)));

            pass.samples.push_back(image.GetValue());
        }

        passes.push_back(std::move(pass));
        return RenderGraphPass(static_cast<uint32>(passes.size() - 1));
    }

    void RenderGraphLayout::SetOutput(const RenderGraphImage image)
    {
        static_cast<void>(GetImageName(image, "set output to"));
        output = image;
    }

    void RenderGraphLayout::ExportImage(const RenderGraphImage image, const Sierra::ImageCommandUsage usage)
    {
        const std::string& imageName = GetImageName(image, "export");
        APP_THROW_IF(usage != Sierra::ImageCommandUsage::MemoryRead && usage != Sierra::ImageCommandUsage::GraphicsRead, Sierra::InvalidValueError(SR_FORMAT("Cannot export render graph image [{0}], as specified usage must be either [ImageCommandUsage::MemoryRead] or [ImageCommandUsage::GraphicsRead]", imageName)));

        // Image is left in a single usage once the graph executes, so everyone reading it must agree on it
        ImageDeclaration& declaration = images[image.GetValue()];
        APP_THROW_IF(declaration.exportUsage != Sierra::ImageCommandUsage::None && declaration.exportUsage != usage, Sierra::InvalidValueError(SR_FORMAT("Cannot export render graph image [{0}], as it is already exported with a different usage", imageName)));

        declaration.exportUsage = usage;
    }

    /* --- PRIVATE METHODS --- */

    const std::string& RenderGraphLayout::GetImageName(const RenderGraphImage image, const std::string_view usage) const
    {
        APP_THROW_IF(image.GetValue() >= images.size(), Sierra::InvalidValueError(SR_FORMAT("Cannot {0} render graph image [{1}], as it does not exist", usage, image.GetValue())));
        return images[image.GetValue()].name;
    }

}
