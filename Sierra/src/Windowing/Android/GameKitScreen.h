//
// Created by Nikolay Kanchevski on 14.12.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_ANDROID
    #error "Including the GameActivityScreen.h file is only allowed in Android builds!"
#endif

#include "../Screen.h"

#include <game-activity/native_app_glue/android_native_app_glue.h>

namespace Sierra
{

    struct GameScreenCreateInfo
    {
        GameActivity* gameActivity = nullptr;
        AConfiguration* configuration = nullptr;
    };

    class SIERRA_API GameKitScreen final : public Screen
    {
    public:
        /* --- CONSTRUCTORS --- */
        explicit GameKitScreen(const GameScreenCreateInfo& createInfo);

        /* --- POLLING METHODS --- */
        void RegisterScreenReorient(ScreenOrientation orientation) override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string_view GetName() const override { return name; }
        [[nodiscard]] u16 GetRefreshRate() const override { return refreshRate; }
        [[nodiscard]] ScreenOrientation GetOrientation() const override { return orientation; }

        [[nodiscard]] i32x2 GetOrigin() const override { return origin; }
        [[nodiscard]] u32 GetWidth() const override { return size.x; }
        [[nodiscard]] u32 GetHeight() const override { return size.y; }

        [[nodiscard]] i32x2 GetWorkAreaOrigin() const override { return workAreaOrigin; }
        [[nodiscard]] u32 GetWorkAreaWidth() const override { return workAreaSize.x; }
        [[nodiscard]] u32 GetWorkAreaHeight() const override { return workAreaSize.y; }

        [[nodiscard]] WindowingBackendType GetBackendType() const override { return WindowingBackendType::GameKit; }

    private:
        AConfiguration* configuration;

        std::string name;
        u16 refreshRate = 0;
        ScreenOrientation orientation = ScreenOrientation::Unknown;

        i32x2 origin = { 0, 0 };
        u32x2 size = { 0, 0 };
        i32x2 workAreaOrigin = { 0, 0 };
        u32x2 workAreaSize = { 0, 0 };

    };

}
