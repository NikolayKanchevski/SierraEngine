//
// Created by Nikolay Kanchevski on 5.11.23.
//

#include "CocoaContext.h"

@interface CocoaApplicationDelegate : NSObject<NSApplicationDelegate>

@end

@implementation CocoaApplicationDelegate

    /* --- MEMBERS --- */
    {
        Sierra::CocoaContext* cocoaContext;
    }

    /* --- CONSTRUCTORS --- */

    - (instancetype) initWithContext: (Sierra::CocoaContext*) initContext
    {
        self = [super init];
        cocoaContext = initContext;
        return self;
    }

    /* --- EVENTS --- */

    - (void) applicationDidChangeScreenParameters: (NSNotification*) notification
    {
        cocoaContext->ReloadScreens();
    }

@end

@interface CocoaWindow : NSWindow

@end

@implementation CocoaWindow

    /* --- CONSTRUCTORS --- */

    - (instancetype) initWithTitle: (const std::string_view) title width: (const u32) width height: (const u32) height
    {
        self = [super initWithContentRect: NSMakeRect(0.0f, 0.0f, static_cast<f32>(width), static_cast<f32>(height)) styleMask: NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable backing: NSBackingStoreBuffered defer: NO];
        [self setTitle: [[[NSString alloc] initWithBytes: title.data() length: title.size() encoding: NSUTF8StringEncoding] autorelease]];
        return self;
    }

    /* --- GETTER METHODS --- */

    - (BOOL) canBecomeKeyWindow
    {
        return YES;
    }

    - (BOOL) canBecomeMainWindow
    {
        return YES;
    }

@end

namespace Sierra
{

    namespace
    {
        void AssignDefaultMenuBar(const NSApplication* const application)
        {
            const NSString* const processName = [[NSProcessInfo processInfo] processName];
            NSMenu* const menuBar = [[NSMenu alloc] init];
            const NSMenuItem* const appMenuItem = [menuBar addItemWithTitle: @"" action: nil keyEquivalent: @""];
            NSMenu* const appMenu = [[NSMenu alloc] init];
            [appMenu addItemWithTitle: [NSString stringWithFormat: @"About %@", processName] action: @selector(orderFrontStandardAboutPanel:) keyEquivalent: @""];
            [appMenu addItem: [NSMenuItem separatorItem]];

            NSMenu* const servicesMenu = [[NSMenu alloc] init];
            [[appMenu addItemWithTitle: @"Services" action: nil keyEquivalent: @""] setSubmenu:servicesMenu];
            [appMenu addItem: [NSMenuItem separatorItem]];
            [appMenu addItemWithTitle: [NSString stringWithFormat: @"Hide %@", processName] action: @selector(hide:) keyEquivalent: @"h"];
            [[appMenu addItemWithTitle: @"Hide Others" action: @selector(hideOtherApplications:) keyEquivalent: @"h"] setKeyEquivalentModifierMask:NSEventModifierFlagOption | NSEventModifierFlagCommand];
            [appMenu addItemWithTitle: @"Show All" action: @selector(unhideAllApplications:) keyEquivalent: @""];
            [appMenu addItem: [NSMenuItem separatorItem]];
            [appMenu addItemWithTitle: [NSString stringWithFormat: @"Quit %@", processName] action: @selector(terminate:) keyEquivalent: @"q"];
            [appMenuItem setSubmenu: appMenu];
            [application setServicesMenu: servicesMenu];
            [servicesMenu release];

            const NSMenuItem* const windowMenuItem = [menuBar addItemWithTitle: @"" action: nil keyEquivalent: @""];
            NSMenu* const windowMenu = [[NSMenu alloc] initWithTitle: @"Window"];
            [windowMenu addItemWithTitle: @"Minimize" action: @selector(performMiniaturize:) keyEquivalent: @"m"];
            [windowMenu addItemWithTitle: @"Zoom" action: @selector(performZoom:) keyEquivalent: @""];
            [windowMenu addItem: [NSMenuItem separatorItem]];
            [windowMenu addItemWithTitle: @"Bring All to Front" action: @selector(arrangeInFront:) keyEquivalent: @""];
            [windowMenu addItem: [NSMenuItem separatorItem]];
            [[windowMenu addItemWithTitle: @"Enter Full Screen" action: @selector(toggleFullScreen:) keyEquivalent: @"f"] setKeyEquivalentModifierMask:NSEventModifierFlagControl | NSEventModifierFlagCommand];
            [application setWindowsMenu: windowMenu];
            [windowMenuItem setSubmenu: windowMenu];
            [windowMenu release];

            // The first menu of the main menu is treated as the application menu, so no further setup is needed for it
            [application setMainMenu: menuBar];
            [menuBar release];
            [appMenu release];
        }
    }

    /* --- CONSTRUCTORS --- */

    CocoaContext::CocoaContext(const CocoaContextCreateInfo& createInfo)
        : application(createInfo.application)
    {
        SR_THROW_IF(createInfo.application == nil, InvalidValueError("Cannot create Cocoa context, as specified application must not be nil"));

        // Entry point assigns a temporary delegate, which is still running its launch callback, so we free and override that
        [[application delegate] release];
        [application setDelegate: [[CocoaApplicationDelegate alloc] initWithContext: this]];

        NSEvent* (^const block)(NSEvent*) = ^NSEvent* (NSEvent* event)
        {
            if ([event modifierFlags] & NSEventModifierFlagCommand) [[application keyWindow] sendEvent: event];
            return event;
        };

        NSDictionary* const defaults = @{@"ApplePressAndHoldEnabled": @NO};
        [[NSUserDefaults standardUserDefaults] registerDefaults: defaults];

        AssignDefaultMenuBar(application);

        // Retrieve monitors
        ReloadScreens();
    }

    void CocoaContext::ReloadScreens()
    {
        screens.clear();

        screens.reserve([[NSScreen screens] count]);
        for (const NSScreen* screen in [NSScreen screens])
        {
            screens.emplace_back(CocoaScreen({ .screen = screen }));
        }
    }

    NSWindow* CocoaContext::CreateWindow(const std::string_view title, const u32 width, const u32 height) const
    {
        NSWindow* const window = [[CocoaWindow alloc] initWithTitle: title width: width height: height];

        // The window is owned and released by the Sierra window, so AppKit must not release it when it is closed
        [window setReleasedWhenClosed: NO];
        [window center];
        [window setCollectionBehavior: NSWindowCollectionBehaviorFullScreenPrimary | NSWindowCollectionBehaviorManaged];
        [window setAcceptsMouseMovedEvents: YES];
        [window setRestorable: NO];
        #if MAC_OS_X_VERSION_MAX_ALLOWED >= 101200
            if ([window respondsToSelector: @selector(setTabbingMode:)]) [window setTabbingMode: NSWindowTabbingModeDisallowed];
        #endif
        return window;
    }

    /* --- GETTER METHODS --- */

    CocoaScreen& CocoaContext::GetWindowScreen(const NSWindow* window)
    {
        return const_cast<CocoaScreen&>(const_cast<const CocoaContext*>(this)->GetWindowScreen(window));
    }

    const CocoaScreen& CocoaContext::GetWindowScreen(const NSWindow* window) const
    {
        const auto iterator = std::find_if(screens.begin(), screens.end(), [window](const CocoaScreen& cocoaScreen) -> bool { return cocoaScreen.GetNSScreen() == [window screen]; });
        return iterator != screens.end() ? *iterator : screens.front();
    }

    /* --- POLLING METHODS --- */

    void CocoaContext::Update()
    {
        NSEvent* event = [application nextEventMatchingMask: NSEventMaskAny untilDate: [NSDate distantPast] inMode: NSDefaultRunLoopMode dequeue: YES];
        while (event != nil)
        {
            [application sendEvent: event];
            event = [application nextEventMatchingMask: NSEventMaskAny untilDate: [NSDate distantPast] inMode: NSDefaultRunLoopMode dequeue: YES];
        }
    }

    /* --- DESTRUCTOR --- */

    CocoaContext::~CocoaContext()
    {
        [[application delegate] release];
        [application setDelegate: nil];
    }

}
