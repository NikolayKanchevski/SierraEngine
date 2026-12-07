//
// Created by Nikolay Kanchevski on 8.10.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_iOS
    #error "Including the UIKitTouchManager.h file is only allowed in iOS builds!"
#endif

#include "../TouchManager.h"

#if defined(__OBJC__)
    #include <UIKit/UIKit.h>
#endif

namespace Sierra
{

    class SIERRA_API UIKitTouchManager final : public TouchManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        UIKitTouchManager() noexcept = default;

        /* --- POLLING METHODS --- */
        void RegisterTouchPress(const Touch& touch) override;
        void RegisterTouchMove(TouchID ID, Vector2 position) override;
        void RegisterTouchRelease(TouchID ID) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::span<const Touch> GetTouches() const noexcept override { return touches; }
        [[nodiscard]] WindowingBackendType GetBackendType() const noexcept override { return WindowingBackendType::UIKit; }

        /* --- COPY SEMANTICS --- */
        UIKitTouchManager(const UIKitTouchManager&) = delete;
        UIKitTouchManager& operator=(const UIKitTouchManager&) = delete;

        /* --- MOVE SEMANTICS --- */
        UIKitTouchManager(UIKitTouchManager&&) noexcept = default;
        UIKitTouchManager& operator=(UIKitTouchManager&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~UIKitTouchManager() noexcept override = default;

    private:
        std::vector<Touch> touches;

        friend class UIKitWindow;
        void Update();

    };

}
