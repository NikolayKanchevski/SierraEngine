//
// Created by Nikolay Kanchevski on 29.10.23.
//

#include "X11WindowManager.h"

#include "X11Window.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    X11WindowManager::X11WindowManager(const X11WindowManagerCreateInfo& createInfo)
        : x11Context(createInfo.x11Context)
    {

    }

    /* --- POLLING METHODS --- */

    void X11WindowManager::EnumerateScreens(const ScreenEnumerationPredicate& Predicate) const
    {
        for (const X11Screen& screen : x11Context.GetScreens())
        {
            Predicate(screen);
        }
    }

    /* --- GETTER METHODS --- */

    const Screen& X11WindowManager::GetWindowScreen(const Window& window) const
    {
        const X11Window& x11Window = static_cast<const X11Window&>(window);

        return x11Context.GetWindowScreen(x11Window.GetX11Window());
    }

}
