//
// Created by Nikolay Kanchevski on 15.11.26.
//

#include "CocoaWindowManager.h"

#include "CocoaWindow.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    CocoaWindowManager::CocoaWindowManager(const CocoaWindowManagerCreateInfo& createInfo)
        : cocoaContext({ .application = [NSApplication sharedApplication] })
    {

    }

    /* --- POLLING METHODS --- */

    void CocoaWindowManager::EnumerateScreens(const ScreenEnumerationPredicate& Predicate) const
    {
        for (const CocoaScreen& screen: cocoaContext.GetScreens())
        {
            Predicate(screen);
        }
    }

    /* --- SETTER METHODS --- */

    const Screen& CocoaWindowManager::GetWindowScreen(const Window& window) const
    {
        const CocoaWindow& cocoaWindow = static_cast<const CocoaWindow&>(window);

        for (const CocoaScreen& screen : cocoaContext.GetScreens())
        {
            if (screen.GetNSScreen() == [cocoaWindow.GetNSWindow() screen])
            {
                return screen;
            }
        }

        return GetPrimaryScreen();
    }

}