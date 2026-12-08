//
// Created by Nikolay Kanchevski on 12.11.26.
//

#pragma once

#include "../../../Core/Base.h"

#if !SR_PLATFORM_LINUX
    #error "Including the WaylandCursorManager.h file is only allowed in Linux builds!"
#endif

#include "../../CursorManager.h"

#include "WaylandContext.h"

namespace Sierra
{

    class WaylandWindow;

    class SIERRA_API WaylandCursorManager final : public CursorManager
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit WaylandCursorManager(const WaylandContext& waylandContext, const WaylandWindow& window);

        /* --- POLLING METHODS --- */
        void RegisterCursorMove(i32x2 position) override;

        /* --- SETTER METHODS --- */
        void SetCursorVisibility(bool visible) override;
        void SetCursorPosition(i32x2 position) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] bool IsCursorVisible() const noexcept override;
        [[nodiscard]] i32x2 GetCursorPosition() const noexcept override;
        [[nodiscard]] f32x2 GetCursorDelta() const noexcept override;
        [[nodiscard]] WindowingBackendType GetBackendType() const noexcept override;

        /* --- COPY SEMANTICS --- */
        WaylandCursorManager(const WaylandCursorManager&) = delete;
        WaylandCursorManager& operator=(const WaylandCursorManager&) = delete;

        /* --- MOVE SEMANTICS --- */
        WaylandCursorManager(WaylandCursorManager&&) = delete;
        WaylandCursorManager& operator=(WaylandCursorManager&&) = delete;

        /* --- DESTRUCTOR --- */
        ~WaylandCursorManager() noexcept override;

    private:
        struct Callbacks;

        const WaylandContext& waylandContext;
        const WaylandWindow& window;

        i32x2 cursorPosition = { 0, 0 };
        i32x2 lastCursorPosition = { 0, 0 };

        bool cursorShown = true;
        bool cursorInside = false;

        // A hidden cursor is locked in place, and has its motion reported relatively instead
        zwp_locked_pointer_v1* lockedPointer = nullptr;
        zwp_relative_pointer_v1* relativePointer = nullptr;
        f32x2 relativeMotion = { 0, 0 };

        friend class WaylandWindow;
        void Update();

        void RegisterCursorEnter(i32x2 position);
        void RegisterCursorLeave();

        void ApplyCursor() const noexcept;
        void LockPointer();
        void UnlockPointer() noexcept;

    };

}
