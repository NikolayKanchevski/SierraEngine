//
// Created by Nikolay Kanchevski on 25.11.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_WINDOWS
    #error "Including the Win32Screen.h file is only allowed in Windows builds!"
#endif

#if !defined(WIN32_LEAN_AND_MEAN)
    #define WIN32_LEAN_AND_MEAN
#endif
#if !defined(NOMINMAX)
    #define NOMINMAX
#endif
#include <Windows.h>

#pragma region Windows Macros // Windows.h defines macros, which collide with names of Sierra's methods, so they are removed
    #undef CreateWindow
    #undef CreateFile
    #undef CreateDirectory
    #undef CopyFile
    #undef MoveFile
    #undef DeleteFile
    #undef GetUserName
#pragma endregion

#include "../Screen.h"

namespace Sierra
{

    struct Win32ScreenCreateInfo
    {
        HMONITOR hMonitor = nullptr;
        f32 scaling = 1.0f;
    };

    class SIERRA_API Win32Screen final : public Screen
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit Win32Screen(const Win32ScreenCreateInfo& createInfo);

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const noexcept override { return name; }
        [[nodiscard]] ScreenOrientation GetOrientation() const noexcept override { return size.x >= size.y ? ScreenOrientation::Landscape : ScreenOrientation::Portrait; }
        [[nodiscard]] u16 GetRefreshRate() const noexcept override { return refreshRate; }

        [[nodiscard]] i32x2 GetOrigin() const noexcept override { return origin; }
        [[nodiscard]] u32 GetWidth() const noexcept override { return size.x; }
        [[nodiscard]] u32 GetHeight() const noexcept override { return size.y; }

        [[nodiscard]] i32x2 GetWorkAreaOrigin() const noexcept override { return workAreaOrigin; }
        [[nodiscard]] u32 GetWorkAreaWidth() const noexcept override { return workAreaSize.x; }
        [[nodiscard]] u32 GetWorkAreaHeight() const noexcept override { return workAreaSize.y; }

        [[nodiscard]] WindowingBackendType GetBackendType() const noexcept override { return WindowingBackendType::Win32; }

        [[nodiscard]] HMONITOR GetHMonitor() const noexcept { return hMonitor; }
        [[nodiscard]] f32 GetScaling() const noexcept { return scaling; }
        [[nodiscard]] bool IsPrimary() const noexcept { return primary; }

        /* --- COPY SEMANTICS --- */
        Win32Screen(const Win32Screen&) = delete;
        Win32Screen& operator=(const Win32Screen&) = delete;

        /* --- MOVE SEMANTICS --- */
        Win32Screen(Win32Screen&&) noexcept = default;
        Win32Screen& operator=(Win32Screen&&) noexcept = default;

        /* --- DESTRUCTOR --- */
        ~Win32Screen() noexcept override = default;

    private:
        HMONITOR hMonitor = nullptr;
        f32 scaling = 1.0f;
        bool primary = false;

        std::string name = "Unknown";
        u16 refreshRate = 0;

        i32x2 origin = { 0, 0 };
        u32x2 size = { 0, 0 };
        i32x2 workAreaOrigin = { 0, 0 };
        u32x2 workAreaSize = { 0, 0 };

    };

}
