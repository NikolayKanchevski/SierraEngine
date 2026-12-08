//
// Created by Nikolay Kanchevski on 31.10.23.
//

#pragma once

#include "../../../Core/Base.h"

#if !SR_PLATFORM_LINUX
    #error "Including the X11Screen.h file is only allowed in Linux builds!"
#endif

#include "../../Screen.h"

#include <X11/extensions/Xrandr.h>

namespace Sierra
{

    struct X11ScreenCreateInfo
    {
        XRRScreenResources* screenResources = nullptr;
        XRRCrtcInfo* crtcInfo = nullptr;
        XRROutputInfo* outputInfo = nullptr;
        const u32x4& workAreaExtents = { 0, 0, 0, 0 };
        f32 scaling = 1.0f;
    };

    class SIERRA_API X11Screen final : public Screen
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit X11Screen(const X11ScreenCreateInfo& createInfo);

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

        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::X11; }

    private:
        std::string name = { };
        i32x2 origin = { 0, 0 };
        u32x2 size = { 0, 0 };
        i32x2 workAreaOrigin = { 0, 0 };
        u32x2 workAreaSize = { 0, 0 };
        u16 refreshRate = 0;

    };

}
