//
// Created by Nikolay Kanchevski on 11.25.26.
//

#include "DeferredRenderer.h"

namespace SierraEngine
{

    namespace
    {
        constexpr Sierra::ImageFormat PREFERRED_ALBEDO_IMAGE_FORMAT = Sierra::ImageFormat::R8G8B8_SRGB;
        constexpr Sierra::ImageFormat PREFERRED_NORMAL_SHININESS_IMAGE_FORMAT = Sierra::ImageFormat::R16G16B16A16_Float;
        constexpr Sierra::ImageFormat PREFERRED_DEPTH_IMAGE_FORMAT = Sierra::ImageFormat::D32_Float;
        constexpr Sierra::ImageFormat PREFERRED_OUTPUT_IMAGE_FORMAT = Sierra::ImageFormat::R8G8B8_UNorm;

        constexpr Sierra::ImageUsage COLOR_IMAGE_USAGE = Sierra::ImageUsage::ColorAttachment | Sierra::ImageUsage::InputAttachment;
        constexpr Sierra::ImageUsage DEPTH_IMAGE_USAGE = Sierra::ImageUsage::DepthAttachment | Sierra::ImageUsage::InputAttachment;
        constexpr Sierra::ImageUsage OUTPUT_IMAGE_USAGE = Sierra::ImageUsage::ColorAttachment | Sierra::ImageUsage::Sample;

        constexpr uint32 GEOMETRY_SUBPASS_INDEX = 0;
        constexpr uint32 ASSEMBLY_SUBPASS_INDEX = 1;

        constexpr uint32 FULLSCREEN_TRIANGLE_VERTEX_COUNT = 3;

        struct GeometryPushConstant
        {
            uint32 sceneUniformBufferID = 0;
            uint32 objectIndex = 0;
            uint32 viewIndex = 0;
        };

        struct alignas(16) AssemblyPushConstant
        {
            uint32 sceneUniformBufferID = 0;
            uint32 viewIndex = 0;
            uint32 debugView = 0;
            float32 exposure = 1.0f;
            Vector3 ambientColor = { 0.0f, 0.0f, 0.0f };
        };
    }

    /* --- CONSTRUCTORS --- */

    DeferredRenderer::DeferredRenderer(const DeferredRendererCreateInfo& createInfo)
    {
        const auto GetSupportedImageFormat = [&createInfo](const Sierra::ImageFormat preferredFormat, const Sierra::ImageUsage usage, const std::string_view imageName) -> Sierra::ImageFormat
        {
            const std::optional<Sierra::ImageFormat> supportedFormat = createInfo.device.GetSupportedImageFormat(preferredFormat, usage);
            APP_THROW_IF(!supportedFormat.has_value(), Sierra::UnsupportedFeatureError(SR_FORMAT("Cannot create deferred renderer, as device [{0}] does not support any suitable {1} image format", createInfo.device.GetName(), imageName)));
            return *supportedFormat;
        };

        albedoFormat = GetSupportedImageFormat(PREFERRED_ALBEDO_IMAGE_FORMAT, COLOR_IMAGE_USAGE, "albedo");
        normalShininessFormat = GetSupportedImageFormat(PREFERRED_NORMAL_SHININESS_IMAGE_FORMAT, COLOR_IMAGE_USAGE, "normal");
        depthFormat = GetSupportedImageFormat(PREFERRED_DEPTH_IMAGE_FORMAT, DEPTH_IMAGE_USAGE, "depth");
        outputFormat = GetSupportedImageFormat(PREFERRED_OUTPUT_IMAGE_FORMAT, OUTPUT_IMAGE_USAGE, "output");

        renderPass = createInfo.device.CreateRenderPass({
            .name = "Render Pass of Deferred Renderer",
            .attachments = {{
                Sierra::RenderPassAttachment {
                    .format = albedoFormat
                },
                Sierra::RenderPassAttachment {
                    .format = normalShininessFormat
                },
                Sierra::RenderPassAttachment {
                    .format = depthFormat,
                },
                Sierra::RenderPassAttachment {
                    .format = outputFormat,
                }
            }},
            .subpassDescriptions = {{
                // G-Buffer Pass
                Sierra::SubpassDescription {
                    .renderTargets = {{ 0, 1, 2 }}
                },
                // Assembly Pass
                Sierra::SubpassDescription {
                    .inputs = {{ 0, 1, 2 }},
                    .renderTargets = {{ 3 }}
                }
            }}
        });

        geometryPipeline = createInfo.device.CreateGraphicsPipeline({
            .name = "Geometry Pipeline of Deferred Renderer",
            .vertexInputs = {{ Sierra::VertexInput::Position_3D, Sierra::VertexInput::Normal_3D, Sierra::VertexInput::UV }},
            .vertexShader = createInfo.geometryVertexShader,
            .fragmentShader = &createInfo.geometryFragmentShader,
            .pushConstantMemorySize = sizeof(GeometryPushConstant),
            .templateRenderPass = *renderPass,
            .subpassIndex = GEOMETRY_SUBPASS_INDEX,
            .cullMode = Sierra::CullMode::Back
        });

        assemblyPipeline = createInfo.device.CreateGraphicsPipeline({
            .name = "Assembly Pipeline of Deferred Renderer",
            .vertexShader = createInfo.assemblyVertexShader,
            .fragmentShader = &createInfo.assemblyFragmentShader,
            .pushConstantMemorySize = sizeof(AssemblyPushConstant),
            .templateRenderPass = *renderPass,
            .subpassIndex = ASSEMBLY_SUBPASS_INDEX
        });
    }

    /* --- POLLING METHODS --- */

    bool DeferredRenderer::CreateRenderTarget(const DrawFrame& drawFrame, const RenderTargetCreateInfo& createInfo, RenderTargetID& outID)
    {
        if (createInfo.dimensions.width == 0 || createInfo.dimensions.height == 0)
        {
            APP_WARNING("Cannot create render target of deferred renderer, as its dimensions [{0}x{1}] must not be zero", createInfo.dimensions.width, createInfo.dimensions.height);
            return false;
        }

        // Shared images only ever grow, so they fit every render target
        if (albedoImage == nullptr || createInfo.dimensions.width > albedoImage->GetWidth() || createInfo.dimensions.height > albedoImage->GetHeight())
        {
            const uint32 sharedWidth = albedoImage != nullptr ? std::max(createInfo.dimensions.width, albedoImage->GetWidth()) : createInfo.dimensions.width;
            const uint32 sharedHeight = albedoImage != nullptr ? std::max(createInfo.dimensions.height, albedoImage->GetHeight()) : createInfo.dimensions.height;
            CreateSharedResources(drawFrame.device, drawFrame.destructionScheduler, { .dimensions = { sharedWidth, sharedHeight } });
        }

        RenderTarget& renderTarget = renderTargets.AddItem(outID);

        renderTarget.outputImage = drawFrame.device.CreateImage({
            .name = SR_FORMAT("Output Image of Deferred Renderer's Render Target [{0}]", outID.GetValue()),
            .dimensions = { createInfo.dimensions.width, createInfo.dimensions.height },
            .format = outputFormat,
            .usage = OUTPUT_IMAGE_USAGE,
            .memoryLocation = Sierra::ImageMemoryLocation::VRAM
        });

        renderTarget.framebuffer = CreateFramebuffer(drawFrame.device, *renderTarget.outputImage);
        return true;
    }

    bool DeferredRenderer::DestroyRenderTarget(const DrawFrame& drawFrame, const RenderTargetID ID)
    {
        RenderTarget* renderTarget = renderTargets.GetItem(ID);
        if (renderTarget == nullptr) return false;

        drawFrame.destructionScheduler.QueueResources(
            std::move(renderTarget->outputImage),
            std::move(renderTarget->framebuffer)
        );

        return renderTargets.RemoveItem(ID);
    }

    void DeferredRenderer::Render(const DrawFrame& drawFrame, const RenderInfo& renderInfo)
    {
        RenderTarget* renderTarget = renderTargets.GetItem(renderInfo.renderTarget);
        if (renderTarget == nullptr)
        {
            APP_WARNING("Cannot render with deferred renderer, as render target [{0}] does not exist", renderInfo.renderTarget.GetValue());
            return;
        }

        uint32 viewIndex = 0;
        if (!renderInfo.sceneResources.AddView(renderInfo.camera, renderInfo.eye, { renderTarget->outputImage->GetWidth(), renderTarget->outputImage->GetHeight() }, viewIndex))
        {
            APP_WARNING("Cannot render with deferred renderer, as no more views can be added to the scene's resources");
            return;
        }
        const uint32 sceneUniformBufferID = renderInfo.sceneResources.GetUniformBufferID().GetValue();

        Sierra::CommandBuffer& commandBuffer = drawFrame.commandBuffer;

        // Shared images were last read by the assembly subpass of the previously rendered render target, and the output by ImGui in previous frames (fresh ones have no previous usage to wait for)
        const Sierra::ImageCommandUsage previousSharedUsage = sharedImagesRendered ? Sierra::ImageCommandUsage::GraphicsRead : Sierra::ImageCommandUsage::None;
        commandBuffer.SynchronizeImageUsage(*albedoImage, { .previousUsage = previousSharedUsage, .nextUsage = Sierra::ImageCommandUsage::ColorWrite });
        commandBuffer.SynchronizeImageUsage(*normalShininessImage, { .previousUsage = previousSharedUsage, .nextUsage = Sierra::ImageCommandUsage::ColorWrite });
        commandBuffer.SynchronizeImageUsage(*depthImage, { .previousUsage = previousSharedUsage, .nextUsage = Sierra::ImageCommandUsage::DepthWrite });
        commandBuffer.SynchronizeImageUsage(*renderTarget->outputImage, { .previousUsage = renderTarget->rendered ? Sierra::ImageCommandUsage::GraphicsRead : Sierra::ImageCommandUsage::None, .nextUsage = Sierra::ImageCommandUsage::ColorWrite });
        sharedImagesRendered = true;
        renderTarget->rendered = true;

        // Geometry subpass
        commandBuffer.BeginRenderPass(*renderPass, *renderTarget->framebuffer);
        {
            commandBuffer.BindPipeline(*geometryPipeline);
            renderInfo.sceneResources.GetArenaAllocator().Bind(drawFrame);

            const std::span<const MeshView> objectMeshes = renderInfo.sceneResources.GetObjectMeshes();
            for (uint32 i = 0; i < objectMeshes.size(); i++)
            {
                const MeshView& mesh = objectMeshes[i];
                if (mesh.indexCount == 0) continue;

                const GeometryPushConstant pushConstant
                {
                    .sceneUniformBufferID = sceneUniformBufferID,
                    .objectIndex = i,
                    .viewIndex = viewIndex
                };
                commandBuffer.PushConstantsAs(pushConstant);
                commandBuffer.DrawIndexed(mesh.indexCount, mesh.indexOffset, mesh.vertexOffset);
            }
        }

        // Assembly subpass
        commandBuffer.BeginNextSubpass();
        {
            commandBuffer.BindPipeline(*assemblyPipeline);

            const AssemblyPushConstant pushConstant
            {
                .sceneUniformBufferID = sceneUniformBufferID,
                .viewIndex = viewIndex,
                .debugView = static_cast<uint32>(renderInfo.debugView),
                .exposure = exposure,
                .ambientColor = ambientColor
            };
            commandBuffer.PushConstantsAs(pushConstant);
            commandBuffer.Draw(FULLSCREEN_TRIANGLE_VERTEX_COUNT, 0);
        }

        commandBuffer.EndRenderPass();

        // Shared images are left in the layout the next render target expects them in, and the output in the one ImGui samples it in
        commandBuffer.SynchronizeImageUsage(*albedoImage, { .previousUsage = Sierra::ImageCommandUsage::ColorWrite, .nextUsage = Sierra::ImageCommandUsage::GraphicsRead });
        commandBuffer.SynchronizeImageUsage(*normalShininessImage, { .previousUsage = Sierra::ImageCommandUsage::ColorWrite, .nextUsage = Sierra::ImageCommandUsage::GraphicsRead });
        commandBuffer.SynchronizeImageUsage(*depthImage, { .previousUsage = Sierra::ImageCommandUsage::DepthWrite, .nextUsage = Sierra::ImageCommandUsage::GraphicsRead });
        commandBuffer.SynchronizeImageUsage(*renderTarget->outputImage, { .previousUsage = Sierra::ImageCommandUsage::ColorWrite, .nextUsage = Sierra::ImageCommandUsage::GraphicsRead });
    }

    /* --- SETTER METHODS --- */

    void DeferredRenderer::SetExposure(const float32 givenExposure) noexcept
    {
        exposure = givenExposure;
    }

    void DeferredRenderer::SetAmbientColor(const ColorRGB givenAmbientColor) noexcept
    {
        ambientColor = givenAmbientColor;
    }

    /* --- GETTER METHODS --- */

    const Sierra::Image* DeferredRenderer::GetRenderTargetOutput(const RenderTargetID ID) const noexcept
    {
        const RenderTarget* renderTarget = renderTargets.GetItem(ID);
        if (renderTarget == nullptr) return nullptr;

        return renderTarget->outputImage.get();
    }

    /* --- PRIVATE METHODS --- */

    void DeferredRenderer::CreateSharedResources(const Sierra::Device& device, Sierra::DestructionScheduler& destructionScheduler, const RenderTargetCreateInfo& createInfo)
    {
        const auto CreateImage = [&device, &createInfo](const std::string_view name, const Sierra::ImageFormat format, const Sierra::ImageUsage usage) -> std::unique_ptr<Sierra::Image>
        {
            return device.CreateImage({
                .name = SR_FORMAT("Shared {0} Image of Deferred Renderer", name),
                .dimensions = { createInfo.dimensions.width, createInfo.dimensions.height },
                .format = format,
                .usage = usage
            });
        };

        if (albedoImage != nullptr)
        {
            destructionScheduler.QueueResources(
                std::move(albedoImage),
                std::move(normalShininessImage),
                std::move(depthImage)
            );
        }

        albedoImage = CreateImage("Albedo", albedoFormat, COLOR_IMAGE_USAGE);
        normalShininessImage = CreateImage("Normal + Shininess", normalShininessFormat, COLOR_IMAGE_USAGE);
        depthImage = CreateImage("Depth", depthFormat, DEPTH_IMAGE_USAGE);
        sharedImagesRendered = false;

        // Framebuffers of existing render targets still reference the old images
        renderTargets.ForEach([this, &device, &destructionScheduler](RenderTarget& renderTarget) -> void
        {
            destructionScheduler.QueueResource(std::move(renderTarget.framebuffer));
            renderTarget.framebuffer = CreateFramebuffer(device, *renderTarget.outputImage);
        });
    }

    std::unique_ptr<Sierra::Framebuffer> DeferredRenderer::CreateFramebuffer(const Sierra::Device& device, const Sierra::Image& outputImage) const
    {
        return device.CreateFramebuffer({
            .name = SR_FORMAT("Framebuffer of Deferred Renderer for [{0}]", outputImage.GetName()),
            .dimensions = { outputImage.GetWidth(), outputImage.GetHeight() },
            .templateRenderPass = *renderPass,
            .attachments = {{
                Sierra::FramebufferAttachment { .image = *albedoImage },
                Sierra::FramebufferAttachment { .image = *normalShininessImage },
                Sierra::FramebufferAttachment { .image = *depthImage },
                Sierra::FramebufferAttachment { .image = outputImage }
            }}
        });
    }

}
