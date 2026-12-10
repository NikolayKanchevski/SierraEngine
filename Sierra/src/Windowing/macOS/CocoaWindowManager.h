//
// Created by Nikolay Kanchevski on 15.11.26.
//

#pragma once

#include "../WindowManager.h"

#include "../../Platform/macOS/CocoaContext.h"

namespace Sierra
{

    struct CocoaWindowManagerCreateInfo
    {

    };

    class SIERRA_API CocoaWindowManager final : public WindowManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit CocoaWindowManager(const CocoaWindowManagerCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        WindowResult CreateWindow(const WindowCreateInfo& createInfo, std::unique_ptr<Window>& outWindow) const override;
        void EnumerateScreens(const ScreenEnumerationPredicate& Predicate) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const Screen& GetPrimaryScreen() const override { return cocoaContext.GetScreens()[0]; } // NOTE: Cocoa has no notion of a primary screen, so the first one reported is used
        [[nodiscard]] const Screen& GetWindowScreen(const Window& window) const override;

        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::Cocoa; }

    private:
        CocoaContext cocoaContext;

    };

}