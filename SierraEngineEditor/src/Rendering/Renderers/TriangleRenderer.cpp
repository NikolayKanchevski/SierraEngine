//
// Created by Nikolay Kanchevski on 11.19.26.
//

#include "TriangleRenderer.h"

namespace SierraEngine
{

    namespace
    {
        constexpr Sierra::ImageFormat PREFERRED_OUTPUT_IMAGE_FORMAT = Sierra::ImageFormat::R8G8B8_UNorm;
        constexpr Sierra::ImageUsage OUTPUT_IMAGE_USAGE = Sierra::ImageUsage::ColorAttachment | Sierra::ImageUsage::Sample;

        constexpr Sierra::ImageFormat PREFERRED_DEPTH_IMAGE_FORMAT = Sierra::ImageFormat::D16_UNorm;
        constexpr Sierra::ImageUsage DEPTH_IMAGE_USAGE = Sierra::ImageUsage::DepthAttachment | Sierra::ImageUsage::Sample;

        // Positions and colors of the triangle's vertices are hardcoded within the shader, so only its three vertices need drawing
        constexpr uint32 TRIANGLE_VERTEX_COUNT = 3;

        struct PushConstant
        {
            Matrix4x4 view = Matrix4x4(1.0f);
            Matrix4x4 projection = Matrix4x4(1.0f);
        };
    }

    /* --- CONSTRUCTORS --- */

    TriangleRenderer::TriangleRenderer(const TriangleRendererCreateInfo& createInfo)
    {
        const std::optional<Sierra::ImageFormat> supportedOutputFormat = createInfo.device.GetSupportedImageFormat(PREFERRED_OUTPUT_IMAGE_FORMAT, OUTPUT_IMAGE_USAGE);
        APP_THROW_IF(!supportedOutputFormat.has_value(), Sierra::UnsupportedFeatureError(SR_FORMAT("Cannot create triangle renderer, as device [{0}] does not support any suitable output image format", createInfo.device.GetName())));
        outputFormat = *supportedOutputFormat;

        const std::optional<Sierra::ImageFormat> supportedDepthFormat = createInfo.device.GetSupportedImageFormat(PREFERRED_DEPTH_IMAGE_FORMAT, DEPTH_IMAGE_USAGE);
        APP_THROW_IF(!supportedDepthFormat.has_value(), Sierra::UnsupportedFeatureError(SR_FORMAT("Cannot create triangle renderer, as device [{0}] does not support any suitable depth image format", createInfo.device.GetName())));
        depthFormat = *supportedDepthFormat;

        renderPass = createInfo.device.CreateRenderPass({
            .name = "Render Pass of Triangle Renderer",
            .attachments = {{
                Sierra::RenderPassAttachment { .format = outputFormat },
                Sierra::RenderPassAttachment { .format = depthFormat }
            }},
            .subpassDescriptions = {{
                Sierra::SubpassDescription { .renderTargets = {{ 0, 1 }} }
            }}
        });

        pipeline = createInfo.device.CreateGraphicsPipeline({
            .name = "Graphics Pipeline of Triangle Renderer",
            .vertexShader = createInfo.vertexShader,
            .fragmentShader = &createInfo.fragmentShader,
            .pushConstantMemorySize = sizeof(PushConstant),
            .templateRenderPass = *renderPass
        });
    }

    /* --- POLLING METHODS --- */

    bool TriangleRenderer::CreateRenderTarget(const DrawFrame& drawFrame, const RenderTargetCreateInfo& createInfo, RenderTargetID& outID)
    {
        if (createInfo.dimensions.width == 0 || createInfo.dimensions.height == 0)
        {
            APP_WARNING("Cannot create render target of triangle renderer, as its dimensions [{0}x{1}] must not be zero", createInfo.dimensions.width, createInfo.dimensions.height);
            return false;
        }

        // Shared images only ever grow, so they fit every render target
        if (depthImage == nullptr || createInfo.dimensions.width > depthImage->GetWidth() || createInfo.dimensions.height > depthImage->GetHeight())
        {
            const uint32 sharedWidth = depthImage != nullptr ? std::max(createInfo.dimensions.width, depthImage->GetWidth()) : createInfo.dimensions.width;
            const uint32 sharedHeight = depthImage != nullptr ? std::max(createInfo.dimensions.height, depthImage->GetHeight()) : createInfo.dimensions.height;
            CreateSharedResources(drawFrame.device, drawFrame.destructionScheduler, { .dimensions = { sharedWidth, sharedHeight } });
        }

        RenderTarget& renderTarget = renderTargets.AddItem(outID);

        renderTarget.outputImage = drawFrame.device.CreateImage({
            .name = SR_FORMAT("Output Image of Triangle Renderer's Render Target [{0}]", outID.GetValue()),
            .dimensions = createInfo.dimensions,
            .format = outputFormat,
            .usage = OUTPUT_IMAGE_USAGE
        });

        renderTarget.framebuffer = CreateFramebuffer(drawFrame.device, *renderTarget.outputImage);
        return true;
    }

    bool TriangleRenderer::DestroyRenderTarget(const DrawFrame& drawFrame, const RenderTargetID ID)
    {
        RenderTarget* renderTarget = renderTargets.GetItem(ID);
        if (renderTarget == nullptr) return false;

        drawFrame.destructionScheduler.QueueResources(
            std::move(renderTarget->framebuffer),
            std::move(renderTarget->outputImage)
        );

        return renderTargets.RemoveItem(ID);
    }

    void TriangleRenderer::Render(const DrawFrame& drawFrame, const RenderInfo& renderInfo)
    {
        RenderTarget* renderTarget = renderTargets.GetItem(renderInfo.renderTarget);
        if (renderTarget == nullptr)
        {
            APP_WARNING("Cannot render with triangle renderer, as render target [{0}] does not exist", renderInfo.renderTarget.GetValue());
            return;
        }

        const Sierra::Image& outputImage = *renderTarget->outputImage;
        Sierra::CommandBuffer& commandBuffer = drawFrame.commandBuffer;

        // The depth image was last written by whichever render target was rendered before this one (whether earlier in this frame, or in a previous one), and the output may still be sampled by ImGui in previous frames (fresh images have no previous usage to wait for)
        commandBuffer.SynchronizeImageUsage(*depthImage, { .previousUsage = sharedImagesRendered ? Sierra::ImageCommandUsage::DepthWrite : Sierra::ImageCommandUsage::None, .nextUsage = Sierra::ImageCommandUsage::DepthWrite });
        commandBuffer.SynchronizeImageUsage(outputImage, { .previousUsage = renderTarget->rendered ? Sierra::ImageCommandUsage::GraphicsRead : Sierra::ImageCommandUsage::None, .nextUsage = Sierra::ImageCommandUsage::ColorWrite });
        sharedImagesRendered = true;
        renderTarget->rendered = true;

        commandBuffer.BeginRenderPass(*renderPass, *renderTarget->framebuffer);
        {
            commandBuffer.BindPipeline(*pipeline);

            const PushConstant pushConstant
            {
                .view = renderInfo.camera.GetViewMatrix(renderInfo.eye),
                .projection = renderInfo.camera.GetProjectionMatrix(static_cast<float32>(outputImage.GetWidth()), static_cast<float32>(outputImage.GetHeight()))
            };
            commandBuffer.PushConstantsAs(pushConstant);

            commandBuffer.Draw(TRIANGLE_VERTEX_COUNT, 0);
        }
        commandBuffer.EndRenderPass();

        commandBuffer.SynchronizeImageUsage(outputImage, { .previousUsage = Sierra::ImageCommandUsage::ColorWrite, .nextUsage = Sierra::ImageCommandUsage::GraphicsRead });
    }

    /* --- GETTER METHODS --- */

    const Sierra::Image* TriangleRenderer::GetRenderTargetOutput(const RenderTargetID ID) const noexcept
    {
        const RenderTarget* renderTarget = renderTargets.GetItem(ID);
        if (renderTarget == nullptr) return nullptr;

        return renderTarget->outputImage.get();
    }

    /* --- PRIVATE METHODS --- */

    void TriangleRenderer::CreateSharedResources(const Sierra::Device& device, Sierra::DestructionScheduler& destructionScheduler, const RenderTargetCreateInfo& createInfo)
    {
        // Frames in flight may still be using the old image
        if (depthImage != nullptr) destructionScheduler.QueueResource(std::move(depthImage));

        depthImage = device.CreateImage({
            .name = "Shared Depth Image of Triangle Renderer",
            .dimensions = { createInfo.dimensions.width, createInfo.dimensions.height },
            .format = depthFormat,
            .usage = DEPTH_IMAGE_USAGE
        });
        sharedImagesRendered = false;

        // Framebuffers of existing render targets still reference the old images
        renderTargets.ForEach([this, &device, &destructionScheduler](RenderTarget& renderTarget) -> void
        {
            destructionScheduler.QueueResource(std::move(renderTarget.framebuffer));
            renderTarget.framebuffer = CreateFramebuffer(device, *renderTarget.outputImage);
        });
    }

    std::unique_ptr<Sierra::Framebuffer> TriangleRenderer::CreateFramebuffer(const Sierra::Device& device, const Sierra::Image& outputImage) const
    {
        return device.CreateFramebuffer({
            .name = SR_FORMAT("Framebuffer of Triangle Renderer for [{0}]", outputImage.GetName()),
            .dimensions = { outputImage.GetWidth(), outputImage.GetHeight() },
            .templateRenderPass = *renderPass,
            .attachments = {{
                Sierra::FramebufferAttachment {
                    .image = outputImage
                },
                Sierra::FramebufferAttachment {
                    .image = *depthImage
                }
            }}
        });
    }
}
