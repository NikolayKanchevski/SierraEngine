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
        void RegisterCursorMove(Vector2Int position) override;
        void RegisterCursorMotion(Vector2 eventDelta);

        /* --- SETTER METHODS --- */
        void SetCursorVisibility(bool visible) override;
        void SetCursorPosition(Vector2Int position) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsCursorVisible() const noexcept override;
        [[nodiscard]] Vector2Int GetCursorPosition() const noexcept override;
        [[nodiscard]] Vector2 GetCursorDelta() const noexcept override;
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

        Vector2Int cursorPosition = { 0, 0 };
        Vector2Int lastCursorPosition = { 0, 0 };

        Vector2 cursorMotion = { 0.0f, 0.0f };
        Vector2 warpDelta = { 0.0f, 0.0f };
        bool cursorShown = true;

        friend class CocoaWindow;
        void Update();

    };

}
