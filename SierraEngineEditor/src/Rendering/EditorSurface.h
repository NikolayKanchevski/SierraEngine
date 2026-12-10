//
// Created by Nikolay Kanchevski on 11.05.24.
//

#pragma once

#include "../Core/ApplicationFrame.h"
#include "ImGui/ImGuiRenderer.h"

namespace SierraEngine
{

    struct EditorSurfaceCreateInfo
    {
        const Sierra::WindowManager& windowManager;
    };

    class EditorSurface final
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit EditorSurface(const CommandFrame& commandFrame, const EditorSurfaceCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        bool Update() const;
        void BeginFrame(const ApplicationFrame& applicationFrame, const CommandFrame& commandFrame);
        void Render(const CommandFrame& commandFrame);
        [[nodiscard]] bool Present(const CommandFrame& commandFrame) const;

        /* --- GETTER METHODS --- */
        [[nodiscard]] Sierra::Window& GetWindow() { return *window; }
        [[nodiscard]] u32 GetCurrentFrameIndex() const { return swapchain->GetCurrentFrameIndex(); };
        [[nodiscard]] u32 GetConcurrentFrameCount() const { return swapchain->GetConcurrentFrameCount(); };

        /* --- COPY SEMANTICS --- */
        EditorSurface(const EditorSurface&) = delete;
        EditorSurface& operator=(const EditorSurface&) = delete;

    private:
        std::unique_ptr<Sierra::Window> window = nullptr;
        std::unique_ptr<Sierra::Swapchain> swapchain = nullptr;
        ImGuiRenderer imGuiRenderer;

        std::unique_ptr<Sierra::RenderPass> renderPass = nullptr;
        std::vector<std::unique_ptr<Sierra::Framebuffer>> framebuffers = { };

        bool swapchainResized = false;
        void CreateFramebuffers(const CommandFrame& commandFrame);

    };

}
