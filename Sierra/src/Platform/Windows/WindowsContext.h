//
// Created by Nikolay Kanchevski on 02.09.23.
//

#pragma once

#include "../../Core/Base.h"

#if !SR_PLATFORM_WINDOWS
    #error "Including the WindowsContext.h file is only allowed in Windows builds!"
#endif

#include "../PlatformContext.h"

#include "Win32Context.h"
#include "../../Files/Windows/Win32FileManager.h"
#include "../../Windowing/Windows/Win32WindowManager.h"

namespace Sierra
{

    class SIERRA_API WindowsContext final : public PlatformContext
    {
    public:
        /* --- CONSTRUCTORS --- */
        WindowsContext();

        /* --- POLLING METHODS --- */
        bool OpenAlertDialog(const AlertDialogOpenInfo& openInfo) const override;
        [[nodiscard]] std::vector<Path> OpenPathSelectionDialog(const PathSelectionDialogOpenInfo& openInfo) const override;
        [[nodiscard]] std::optional<Path> OpenPathSaveDialog(const PathSaveDialogOpenInfo& openInfo) const override;
        bool OpenPath(const Path& path) const override;

        /* --- GETTER METHODS --- */
        [[nodiscard]] std::string GetUserName() const override;
        [[nodiscard]] const WindowManager& GetWindowManager() const override { return windowManager; }
        [[nodiscard]] const FileManager& GetFileManager() const override { return fileManager; }
        [[nodiscard]] PlatformType GetType() const override { return PlatformType::Windows; }

    private:
        Win32Context win32Context;
        Win32WindowManager windowManager;
        Win32FileManager fileManager = { };

        void Update() override;

    };

}
