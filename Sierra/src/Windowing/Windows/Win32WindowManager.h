//
// Created by Nikolay Kanchevski on 19.11.26.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_WINDOWS
    #error "Including the Win32WindowManager.h file is only allowed in Windows builds!"
#endif

#include "../WindowManager.h"

#include "Win32Screen.h"
#include "../../Platform/Windows/Win32Context.h"

namespace Sierra
{

    struct Win32WindowManagerCreateInfo
    {
        Win32Context& win32Context;
    };

    class SIERRA_API Win32WindowManager final : public WindowManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit Win32WindowManager(const Win32WindowManagerCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        WindowResult CreateWindow(const WindowCreateInfo& createInfo, std::unique_ptr<Window>& outWindow) const override;
        void EnumerateScreens(const ScreenEnumerationPredicate& Predicate) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const Screen& GetPrimaryScreen() const override { return win32Context.GetPrimaryScreen(); }
        [[nodiscard]] const Screen& GetWindowScreen(const Window& window) const override;

        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::Win32; }

    private:
        Win32Context& win32Context;

    };

}
