//
// Created by Nikolay Kanchevski on 3.10.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_macOS
    #error "Including the CocoaCursorManager.h file is only allowed in macOS builds!"
#endif

#if defined(__OBJC__)
    #include <Cocoa/Cocoa.h>
#else
    namespace Sierra
    {
        using NSWindow = void;
    }
#endif

#include "../CursorManager.h"

namespace Sierra
{

    class SIERRA_API CocoaCursorManager final : public CursorManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit CocoaCursorManager(const NSWindow* window);

        /* --- POLLING METHODS --- */
        void RegisterCursorMove(i32x2 position) override;
        void RegisterCursorMotion(f32x2 eventDelta);

        /* --- SETTER METHODS --- */
        void SetCursorVisibility(bool visible) override;
        void SetCursorPosition(i32x2 position) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsCursorVisible() const noexcept override;
        [[nodiscard]] i32x2 GetCursorPosition() const noexcept override;
        [[nodiscard]] f32x2 GetCursorDelta() const noexcept override;
        [[nodiscard]] WindowingBackendType GetBackendType() const noexcept override;

        /* --- COPY SEMANTICS --- */
        CocoaCursorManager(const CocoaCursorManager&) = delete;
        CocoaCursorManager& operator=(const CocoaCursorManager&) = delete;

        /* --- MOVE SEMANTICS --- */
        CocoaCursorManager(CocoaCursorManager&&) noexcept = default;
        CocoaCursorManager& operator=(CocoaCursorManager&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~CocoaCursorManager() noexcept override = default;

    private:
        const NSWindow* window;

        i32x2 cursorPosition = { 0, 0 };
        i32x2 lastCursorPosition = { 0, 0 };

        f32x2 cursorMotion = { 0.0f, 0.0f };
        f32x2 warpDelta = { 0.0f, 0.0f };
        bool cursorShown = true;

        friend class CocoaWindow;
        void Update();

    };

}
