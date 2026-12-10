//
// Created by Nikolay Kanchevski on 12.11.26.
//

#pragma once

#include "../../../Core/Base.h"

#if !SR_PLATFORM_LINUX
    #error "Including the WaylandWindowManager.h file is only allowed in Linux builds!"
#endif

#include "../../WindowManager.h"

#include "WaylandScreen.h"
#include "WaylandContext.h"

namespace Sierra
{

    struct WaylandWindowManagerCreateInfo
    {
        WaylandContext& waylandContext;
    };

    class SIERRA_API WaylandWindowManager final : public WindowManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit WaylandWindowManager(const WaylandWindowManagerCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        WindowResult CreateWindow(const WindowCreateInfo& createInfo, std::unique_ptr<Window>& outWindow) const override;
        void EnumerateScreens(const ScreenEnumerationPredicate& Predicate) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const Screen& GetPrimaryScreen() const override { return *waylandContext.GetScreens()[0]; } // NOTE: Wayland has no notion of a primary screen, so the first one reported is used
        [[nodiscard]] const Screen& GetWindowScreen(const Window& window) const override;

        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::Wayland; }

    private:
        WaylandContext& waylandContext;

    };

}
