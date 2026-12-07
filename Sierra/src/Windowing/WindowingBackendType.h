//
// Created by Nikolay Kanchevski on 8.10.24.
//

#pragma once

#include "../Core/Base.h"

namespace Sierra
{

    enum class WindowingBackendType : uint8
    {
        Win32,
        X11,
        Wayland,
        Cocoa,
        GameKit,
        UIKit
    };

}