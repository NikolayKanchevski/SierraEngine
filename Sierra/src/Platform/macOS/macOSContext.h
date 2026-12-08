    //
// Created by Nikolay Kanchevski on 03.09.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_macOS
    #error "Including the macOSContext.h file is only allowed in macOS builds!"
#endif

#include "../PlatformContext.h"

#include "../../Files/Apple/FoundationFileManager.h"
#include "../../Windowing/macOS/CocoaWindowManager.h"

namespace Sierra
{

    class SIERRA_API macOSContext final : public PlatformContext
    {
    public:
        /* --- CONSTRUCTORS --- */
        macOSContext();

        /* --- POLLING METHODS --- */
        [[nodiscard]] const WindowManager& GetWindowManager() const override { return windowManager; }
        [[nodiscard]] const FileManager& GetFileManager() const override { return fileManager; }

        bool OpenAlertDialog(const AlertDialogOpenInfo& openInfo) const override;
        [[nodiscard]] std::vector<Path> OpenPathSelectionDialog(const PathSelectionDialogOpenInfo& openInfo) const override;
        [[nodiscard]] std::optional<Path> OpenPathSaveDialog(const PathSaveDialogOpenInfo& openInfo) const override;
        bool OpenPath(const Path& path) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string GetUserName() const override;

        [[nodiscard]] PlatformType GetType() const override { return PlatformType::macOS; }
        [[nodiscard]] HostMemoryUsage GetMemoryUsage() const override;

    private:
        CocoaWindowManager windowManager;
        FoundationFileManager fileManager;

        void Update() override { };

    };

}