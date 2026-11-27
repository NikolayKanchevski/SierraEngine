//
// Created by Nikolay Kanchevski on 11.25.26.
//

#pragma once

namespace SierraEngine
{

    struct DeferredRendererCreateInfo
    {
        const Sierra::Device& device;

        const Sierra::Shader& geometryVertexShader;
        const Sierra::Shader& geometryFragmentShader;

        const Sierra::Shader& assemblyVertexShader;
        const Sierra::Shader& assemblyFragmentShader;
    };

    class DeferredRenderer final : public Renderer
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit DeferredRenderer(const DeferredRendererCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool CreateRenderTarget(const DrawFrame& drawFrame, const RenderTargetCreateInfo& createInfo, RenderTargetID& outID) override;
        bool DestroyRenderTarget(const DrawFrame& drawFrame, RenderTargetID ID) override;

        void Render(const DrawFrame& drawFrame, const RenderInfo& renderInfo) override;

        /* --- SETTER METHODS --- */
        void SetExposure(float32 exposure) noexcept;
        void SetAmbientColor(ColorRGB ambientColor) noexcept;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const Sierra::Image* GetRenderTargetOutput(RenderTargetID ID) const noexcept override;

        /* --- COPY SEMANTICS --- */
        DeferredRenderer(const DeferredRenderer&) = delete;
        DeferredRenderer& operator=(const DeferredRenderer&) = delete;

        /* --- MOVE SEMANTICS --- */
        DeferredRenderer(DeferredRenderer&&) noexcept = default;
        DeferredRenderer& operator=(DeferredRenderer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~DeferredRenderer() noexcept override = default;

    private:
        Sierra::ImageFormat albedoFormat = Sierra::ImageFormat::Undefined;
        Sierra::ImageFormat normalShininessFormat = Sierra::ImageFormat::Undefined;
        Sierra::ImageFormat depthFormat = Sierra::ImageFormat::Undefined;

        Sierra::ImageFormat outputFormat = Sierra::ImageFormat::Undefined;
        std::unique_ptr<Sierra::RenderPass> renderPass = nullptr;
        std::unique_ptr<Sierra::GraphicsPipeline> geometryPipeline = nullptr;
        std::unique_ptr<Sierra::GraphicsPipeline> assemblyPipeline = nullptr;

        float32 exposure = 1.0f;
        ColorRGB ambientColor = { 0.03f, 0.04f, 0.05f };

        struct RenderTarget
        {
            std::unique_ptr<Sierra::Image> outputImage = nullptr;
            std::unique_ptr<Sierra::Framebuffer> framebuffer = nullptr;

            bool rendered = false; // Whether images have been rendered to (and are thus in use by previous frames) yet
        };
        Sierra::HandleManager<RenderTargetID, RenderTarget> renderTargets = { };

        // Render targets are rendered one after another, so they all write to the same images, which are as large as the largest of them
        std::unique_ptr<Sierra::Image> albedoImage = nullptr;
        std::unique_ptr<Sierra::Image> normalShininessImage = nullptr;
        std::unique_ptr<Sierra::Image> depthImage = nullptr;
        std::unique_ptr<Sierra::Buffer> uniformBuffer = nullptr;
        bool sharedImagesRendered = false;

        void CreateSharedResources(const Sierra::Device& device, Sierra::DestructionScheduler& destructionScheduler, const RenderTargetCreateInfo& createInfo);

        [[nodiscard]] std::unique_ptr<Sierra::Framebuffer> CreateFramebuffer(const Sierra::Device& device, const Sierra::Image& outputImage) const;
        void UploadFrameData(const DrawFrame& drawFrame, const RenderInfo& renderInfo, const RenderTarget& renderTarget);

    };

}
