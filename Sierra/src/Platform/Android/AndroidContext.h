//
// Created by Nikolay Kanchevski on 30.11.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_ANDROID
    #error "Including the AndroidContext.h file is only allowed in Android builds!"
#endif

#include "../PlatformContext.h"

#include "GameKitContext.h"

namespace Sierra
{

    class SIERRA_API AndroidContext final : public PlatformContext
    {
    public:
        /* --- CONSTRUCTORS --- */
        AndroidContext();

        /* --- POLLING METHODS --- */
        [[nodiscard]] std::unique_ptr<Window> CreateWindow(const WindowCreateInfo& createInfo) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] const FileManager& GetFileManager() const override { return *fileManager; }

        [[nodiscard]] Screen& GetPrimaryScreen() override { return gameKitContext.GetScreen(); }
        [[nodiscard]] Screen& GetWindowScreen(const Window& window) override { return gameKitContext.GetScreen(); }
        void EnumerateScreens(const ScreenEnumerationPredicate& Predicate) override { Predicate(gameKitContext.GetScreen()); }

        [[nodiscard]] PlatformType GetType() const override { return PlatformType::Android; }
        [[nodiscard]] GameKitContext& GetGameKitContext() { return gameKitContext; }

    private:
        GameKitContext gameKitContext;
        FileManager* fileManager = nullptr; // TODO:

        inline static android_app* app = nullptr;
        friend void ::android_main(android_app*);

    };

}