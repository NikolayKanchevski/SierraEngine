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
        [[nodiscard]] std::string_view GetName() const override { return name; }
        [[nodiscard]] ScreenOrientation GetOrientation() const override { return size.x >= size.y ? ScreenOrientation::Landscape : ScreenOrientation::Portrait; }
        [[nodiscard]] u16 GetRefreshRate() const override { return refreshRate; }

        [[nodiscard]] i32x2 GetOrigin() const override { return origin; }
        [[nodiscard]] u32 GetWidth() const override { return size.x; }
        [[nodiscard]] u32 GetHeight() const override { return size.y; }

        [[nodiscard]] i32x2 GetWorkAreaOrigin() const override { return workAreaOrigin; }
        [[nodiscard]] u32 GetWorkAreaWidth() const override { return workAreaSize.x; }
        [[nodiscard]] u32 GetWorkAreaHeight() const override { return workAreaSize.y; }

        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::Win32; }

        [[nodiscard]] HMONITOR GetHMonitor() const { return hMonitor; }
        [[nodiscard]] f32 GetScaling() const { return scaling; }
        [[nodiscard]] bool IsPrimary() const { return primary; }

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
