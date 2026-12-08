//
// Created by Nikolay Kanchevski on 10.11.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_iOS
    #error "Including the UIKitScreen.h file is only allowed in iOS builds!"
#endif

#if defined(__OBJC__)
    #include <UIKit/UIKit.h>
#else
    namespace Sierra
    {
        #define nil nullptr
        using UIScreen = void;
        using UIInterfaceOrientationMask = unsigned long;
    }
#endif
#include "../Screen.h"

namespace Sierra
{

    struct UIKitScreenCreateInfo
    {
        const UIScreen* screen;
    };

    class SIERRA_API UIKitScreen final : public Screen
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit UIKitScreen(const UIKitScreenCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void RegisterScreenReorient(ScreenOrientation orientation) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const noexcept override { return name; }
        [[nodiscard]] u16 GetRefreshRate() const noexcept override { return refreshRate; }
        [[nodiscard]] ScreenOrientation GetOrientation() const noexcept override { return orientation; }

        [[nodiscard]] i32x2 GetOrigin() const noexcept override { return origin; }
        [[nodiscard]] u32 GetWidth() const noexcept override { return size.x; }
        [[nodiscard]] u32 GetHeight() const noexcept override { return size.y; }

        [[nodiscard]] i32x2 GetWorkAreaOrigin() const noexcept override { return workAreaOrigin; }
        [[nodiscard]] u32 GetWorkAreaWidth() const noexcept override { return workAreaSize.x; }
        [[nodiscard]] u32 GetWorkAreaHeight() const noexcept override { return workAreaSize.y; }

        [[nodiscard]] WindowingBackendType GetBackendType() const noexcept override { return WindowingBackendType::UIKit; }

        /* --- COPY SEMANTICS --- */
        UIKitScreen(const UIKitScreen&) = delete;
        UIKitScreen& operator=(const UIKitScreen&) = delete;

        /* --- MOVE SEMANTICS --- */
        UIKitScreen(UIKitScreen&&) noexcept = default;
        UIKitScreen& operator=(UIKitScreen&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~UIKitScreen() noexcept override;

    private:
        const void* /* UIKitScreenEventWrapper* */ eventWrapper = nullptr;

        std::string name;
        u16 refreshRate = 0;
        ScreenOrientation orientation = ScreenOrientation::Unknown;

        i32x2 origin = { 0, 0 };
        u32x2 size = { 0, 0 };
        i32x2 workAreaOrigin = { 0, 0 };
        u32x2 workAreaSize = { 0, 0 };

    };

}
