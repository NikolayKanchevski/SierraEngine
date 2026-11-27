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

        constexpr uint32 MAX_POINT_LIGHT_COUNT = 10;
        constexpr uint32 FULLSCREEN_TRIANGLE_VERTEX_COUNT = 3;

        // Must match the constant and the layouts of the structs with the same names in DeferredCommon.slang
        struct PointLightData
        {
            Vector4 positionRadius = { 0.0f, 0.0f, 0.0f, 0.0f };
            Vector4 color = { 0.0f, 0.0f, 0.0f, 0.0f };
        };

        struct UniformBuffer
        {
            Matrix4x4 viewProjection = Matrix4x4(1.0f);
            Matrix4x4 inverseViewProjection = Matrix4x4(1.0f);
            Vector4 cameraPosition = { 0.0f, 0.0f, 0.0f, 0.0f };
            Vector4 directionalLightDirection = { 0.0f, 0.0f, 0.0f, 0.0f };
            Vector4 directionalLightColor = { 0.0f, 0.0f, 0.0f, 0.0f };
            Vector4 ambientColor = { 0.0f, 0.0f, 0.0f, 0.0f };
            float32 exposure = 1.0f;
            uint32 pointLightCount = 0;
            alignas(16) std::array<PointLightData, MAX_POINT_LIGHT_COUNT> pointLights = { }; // Arrays within uniform buffers start at multiples of 16 bytes
        };

        struct GeometryPushConstant
        {
            Matrix4x4 model = Matrix4x4(1.0f);
            Vector3 albedoColor = { 1.0f, 1.0f, 1.0f };
            float32 shininess = 0.0f;
            uint32 uniformBufferID = 0;
        };

        struct AssemblyPushConstant
        {
            uint32 uniformBufferID = 0;
            uint32 debugView = 0;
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
            .pushConstantSize = sizeof(GeometryPushConstant),
            .templateRenderPass = *renderPass,
            .subpassIndex = GEOMETRY_SUBPASS_INDEX,
            .cullMode = Sierra::CullMode::Back
        });

        assemblyPipeline = createInfo.device.CreateGraphicsPipeline({
            .name = "Assembly Pipeline of Deferred Renderer",
            .vertexShader = createInfo.assemblyVertexShader,
            .fragmentShader = &createInfo.assemblyFragmentShader,
            .pushConstantSize = sizeof(AssemblyPushConstant),
            .templateRenderPass = *renderPass,
            .subpassIndex = ASSEMBLY_SUBPASS_INDEX
        });

        uniformBuffer = createInfo.device.CreateBuffer({
            .name = "Uniform Buffer of Deferred Renderer",
            .memorySize = sizeof(UniformBuffer),
            .usage = Sierra::BufferUsage::Uniform | Sierra::BufferUsage::DestinationMemory
        });
    }

    /* --- POLLING METHODS --- */

    bool DeferredRenderer::CreateRenderTarget(const DrawFrame& drawFrame, const RenderTargetCreateInfo& createInfo, RenderTargetID& outID)
    {
        if (createInfo.width == 0 || createInfo.height == 0)
        {
            APP_WARNING("Cannot create render target of deferred renderer, as its dimensions [{0}x{1}] must not be zero", createInfo.width, createInfo.height);
            return false;
        }

        // Shared images only ever grow, so they fit every render target
        if (albedoImage == nullptr || createInfo.width > albedoImage->GetWidth() || createInfo.height > albedoImage->GetHeight())
        {
            const uint32 sharedWidth = albedoImage != nullptr ? std::max(createInfo.width, albedoImage->GetWidth()) : createInfo.width;
            const uint32 sharedHeight = albedoImage != nullptr ? std::max(createInfo.height, albedoImage->GetHeight()) : createInfo.height;
            CreateSharedResources(drawFrame.device, drawFrame.destructionScheduler, { .width = sharedWidth, .height = sharedHeight });
        }

        RenderTarget& renderTarget = renderTargets.AddItem(outID);

        renderTarget.outputImage = drawFrame.device.CreateImage({
            .name = SR_FORMAT("Output Image of Deferred Renderer's Render Target [{0}]", outID.GetValue()),
            .width = createInfo.width,
            .height = createInfo.height,
            .format = outputFormat,
            .usage = OUTPUT_IMAGE_USAGE,
            .memoryLocation = Sierra::ImageMemoryLocation::GPU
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

        Sierra::CommandBuffer& commandBuffer = drawFrame.commandBuffer;
        UploadFrameData(drawFrame, renderInfo, *renderTarget);

        // Shared images were last read by the assembly subpass of the previously rendered render target, and the output by ImGui in previous frames (fresh ones have no previous usage to wait for)
        const Sierra::ImageCommandUsage previousSharedUsage = sharedImagesRendered ? Sierra::ImageCommandUsage::GraphicsRead : Sierra::ImageCommandUsage::None;
        commandBuffer.SynchronizeImageUsage(*albedoImage, { .previousUsage = previousSharedUsage, .nextUsage = Sierra::ImageCommandUsage::ColorWrite });
        commandBuffer.SynchronizeImageUsage(*normalShininessImage, { .previousUsage = previousSharedUsage, .nextUsage = Sierra::ImageCommandUsage::ColorWrite });
        commandBuffer.SynchronizeImageUsage(*depthImage, { .previousUsage = previousSharedUsage, .nextUsage = Sierra::ImageCommandUsage::DepthWrite });
        commandBuffer.SynchronizeImageUsage(*renderTarget->outputImage, { .previousUsage = renderTarget->rendered ? Sierra::ImageCommandUsage::GraphicsRead : Sierra::ImageCommandUsage::None, .nextUsage = Sierra::ImageCommandUsage::ColorWrite });
        sharedImagesRendered = true;
        renderTarget->rendered = true;

        const uint32 uniformBufferID = uniformBuffer->GetUniformID().GetValue();
        commandBuffer.BeginRenderPass(*renderPass, *renderTarget->framebuffer);

        // Geometry subpass
        {
            commandBuffer.BeginGraphicsPipeline(*geometryPipeline);
            renderInfo.scene.GetArenaAllocator().Bind(drawFrame);

            const Scene::ComponentCallback<const WorldTransform, const MeshRenderer> DrawMesh = [&commandBuffer, uniformBufferID](const WorldTransform& worldTransform, const MeshRenderer& meshRenderer) -> void
            {
                const MeshView& mesh = meshRenderer.GetMesh();
                if (!meshRenderer.IsEnabled() || mesh.indexCount == 0) return;

                const GeometryPushConstant pushConstant
                {
                    .model = worldTransform.GetMatrix(),
                    .albedoColor = meshRenderer.GetAlbedoColor(),
                    .shininess = meshRenderer.GetShininess(),
                    .uniformBufferID = uniformBufferID
                };
                commandBuffer.PushConstantsAs(pushConstant);
                commandBuffer.DrawIndexed(mesh.indexCount, mesh.indexOffset, mesh.vertexOffset);
            };
            renderInfo.scene.ForEachComponentPair<WorldTransform, MeshRenderer>(DrawMesh);

            commandBuffer.EndGraphicsPipeline();
        }

        commandBuffer.BeginNextSubpass();

        // Assembly subpass
        {
            commandBuffer.BeginGraphicsPipeline(*assemblyPipeline);

            const AssemblyPushConstant pushConstant
            {
                .uniformBufferID = uniformBufferID,
                .debugView = static_cast<uint32>(renderInfo.debugView)
            };
            commandBuffer.PushConstantsAs(pushConstant);
            commandBuffer.Draw(FULLSCREEN_TRIANGLE_VERTEX_COUNT, 0);

            commandBuffer.EndGraphicsPipeline();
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
                .width = createInfo.width,
                .height = createInfo.height,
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
            .width = outputImage.GetWidth(),
            .height = outputImage.GetHeight(),
            .templateRenderPass = *renderPass,
            .attachments = {{
                Sierra::FramebufferAttachment { .image = *albedoImage },
                Sierra::FramebufferAttachment { .image = *normalShininessImage },
                Sierra::FramebufferAttachment { .image = *depthImage },
                Sierra::FramebufferAttachment { .image = outputImage }
            }}
        });
    }

    void DeferredRenderer::UploadFrameData(const DrawFrame& drawFrame, const RenderInfo& renderInfo, const RenderTarget& renderTarget)
    {
        const Scene& scene = renderInfo.scene;
        const float32 width = static_cast<float32>(renderTarget.outputImage->GetWidth());
        const float32 height = static_cast<float32>(renderTarget.outputImage->GetHeight());

        UniformBuffer frameData
        {
            .viewProjection = renderInfo.camera.GetProjectionMatrix(width, height) * renderInfo.camera.GetViewMatrix(renderInfo.eye),
            .cameraPosition = Vector4(renderInfo.eye.GetPosition(), 1.0f),
            .ambientColor = Vector4(ambientColor, 0.0f),
            .exposure = exposure
        };
        frameData.inverseViewProjection = glm::inverse(frameData.viewProjection);

        // Only a single directional light is supported, so any beyond the first are ignored
        bool directionalLightFound = false;
        const Scene::ComponentCallback<const WorldTransform, const DirectionalLight> AddDirectionalLight = [&frameData, &directionalLightFound](const WorldTransform& worldTransform, const DirectionalLight& directionalLight) -> void
        {
            if (directionalLightFound || !directionalLight.IsEnabled()) return;

            frameData.directionalLightDirection = Vector4(worldTransform.GetForwardDirection(), 0.0f);
            frameData.directionalLightColor = Vector4(directionalLight.GetColor() * directionalLight.GetIntensity(), 0.0f);
            directionalLightFound = true;
        };
        scene.ForEachComponentPair<WorldTransform, DirectionalLight>(AddDirectionalLight);

        // Point lights beyond what the uniform buffer can hold are ignored
        const Scene::ComponentCallback<const WorldTransform, const PointLight> AddPointLight = [&frameData](const WorldTransform& worldTransform, const PointLight& pointLight) -> void
        {
            if (frameData.pointLightCount >= MAX_POINT_LIGHT_COUNT || !pointLight.IsEnabled() || pointLight.GetRadius() <= 0.0f) return;
            frameData.pointLights[frameData.pointLightCount++] = { .positionRadius = Vector4(worldTransform.GetPosition(), pointLight.GetRadius()), .color = Vector4(pointLight.GetColor() * pointLight.GetIntensity(), 0.0f) };
        };
        scene.ForEachComponentPair<WorldTransform, PointLight>(AddPointLight);

        // A fresh staging buffer is used every time, as frames in flight may still be copying from previous ones
        std::unique_ptr<Sierra::Buffer> stagingBuffer = drawFrame.device.CreateBuffer({
            .name = SR_FORMAT("Staging Buffer of Deferred Renderer's Render Target [{0}]", renderInfo.renderTarget.GetValue()),
            .memorySize = sizeof(UniformBuffer),
            .usage = Sierra::BufferUsage::SourceMemory,
            .memoryLocation = Sierra::BufferMemoryLocation::RAM
        });
        stagingBuffer->WriteAs(0, frameData);

        Sierra::CommandBuffer& commandBuffer = drawFrame.commandBuffer;
        commandBuffer.SynchronizeBufferUsage(*stagingBuffer, { .nextUsage = Sierra::BufferCommandUsage::MemoryRead, .memorySize = sizeof(UniformBuffer) });

        // The uniform buffer is shared as well, so overwriting it must wait for shaders of previously rendered render targets to have read it
        commandBuffer.SynchronizeBufferUsage(*uniformBuffer, { .previousUsage = Sierra::BufferCommandUsage::GraphicsRead, .nextUsage = Sierra::BufferCommandUsage::MemoryWrite, .memorySize = sizeof(UniformBuffer) });
        commandBuffer.CopyBufferToBuffer(*stagingBuffer, *uniformBuffer, { .memorySize = sizeof(UniformBuffer) });
        commandBuffer.SynchronizeBufferUsage(*uniformBuffer, { .previousUsage = Sierra::BufferCommandUsage::MemoryWrite, .nextUsage = Sierra::BufferCommandUsage::GraphicsRead, .memorySize = sizeof(UniformBuffer) });

        drawFrame.destructionScheduler.QueueResource(std::move(stagingBuffer));
    }

}
