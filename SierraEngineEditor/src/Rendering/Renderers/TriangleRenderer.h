//
// Created by Nikolay Kanchevski on 11.19.26.
//

#pragma once

namespace SierraEngine
{

    struct TriangleRendererCreateInfo
    {
        const Sierra::Device& device;

        const Sierra::Shader& vertexShader;
        const Sierra::Shader& fragmentShader;
    };

    class TriangleRenderer final : public Renderer
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit TriangleRenderer(const TriangleRendererCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        [[nodiscard]] bool CreateRenderTarget(const DrawFrame& drawFrame, const RenderTargetCreateInfo& createInfo, RenderTargetID& outID) override;
        bool DestroyRenderTarget(const DrawFrame& drawFrame, RenderTargetID ID) override;

        void Render(const DrawFrame& drawFrame, const RenderInfo& renderInfo) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const Sierra::Image* GetRenderTargetOutput(RenderTargetID ID) const noexcept override;

        /* --- COPY SEMANTICS --- */
        TriangleRenderer(const TriangleRenderer&) = delete;
        TriangleRenderer& operator=(const TriangleRenderer&) = delete;

        /* --- MOVE SEMANTICS --- */
        TriangleRenderer(TriangleRenderer&&) noexcept = default;
        TriangleRenderer& operator=(TriangleRenderer&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~TriangleRenderer() noexcept override = default;

    private:
        Sierra::ImageFormat outputFormat = Sierra::ImageFormat::Undefined;
        Sierra::ImageFormat depthFormat = Sierra::ImageFormat::Undefined;

        std::unique_ptr<Sierra::RenderPass> renderPass = nullptr;
        std::unique_ptr<Sierra::GraphicsPipeline> pipeline = nullptr;

        struct RenderTarget
        {
            std::unique_ptr<Sierra::Image> outputImage = nullptr;
            std::unique_ptr<Sierra::Framebuffer> framebuffer = nullptr;
            bool rendered = false; // Whether images have been rendered to (and are thus in use by previous frames) yet
        };
        Sierra::HandleManager<RenderTargetID, RenderTarget> renderTargets = { };

        std::unique_ptr<Sierra::Image> depthImage = nullptr;
        bool sharedImagesRendered = false;

        void CreateSharedResources(const Sierra::Device& device, Sierra::DestructionScheduler& destructionScheduler, const RenderTargetCreateInfo& createInfo);
        [[nodiscard]] std::unique_ptr<Sierra::Framebuffer> CreateFramebuffer(const Sierra::Device& device, const Sierra::Image& outputImage) const;

    };

}
