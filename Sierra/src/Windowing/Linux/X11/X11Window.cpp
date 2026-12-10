//
// Created by Nikolay Kanchevski on 26.08.23.
//

#include "X11Window.h"

#include <unistd.h>
#include <X11/Xmd.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>

#include "X11WindowManager.h"

// X11 defines Success as a macro, which clashes with the result enums
#undef Success

namespace Sierra
{

    namespace
    {
        // Buttons, which X11 reports scrolling as (Xlib only defines the first five buttons)
        constexpr u32 SCROLL_UP_BUTTON = 4;
        constexpr u32 SCROLL_DOWN_BUTTON = 5;
        constexpr u32 SCROLL_LEFT_BUTTON = 6;
        constexpr u32 SCROLL_RIGHT_BUTTON = 7;

        // Action field of _NET_WM_STATE client messages
        constexpr long NET_WM_STATE_REMOVE = 0;
        constexpr long NET_WM_STATE_ADD = 1;

        // Largest size a window can have along an axis, which stands in for axes without a maximum size limit
        constexpr int MAXIMUM_WINDOW_EXTENT = std::numeric_limits<i16>::max();

        // Source indication of client messages, stating that they come from an application (as opposed to a pager or taskbar)
        constexpr long SOURCE_APPLICATION = 1;

        // Scrolling is reported as presses of buttons 4 to 7, which are not buttons of their own
        [[nodiscard]] bool IsScrollButton(const u32 button)
        {
            return button >= SCROLL_UP_BUTTON && button <= SCROLL_RIGHT_BUTTON;
        }

        // Vertical scroll is positive when scrolling up, and horizontal is positive when scrolling right, as on the other platforms
        [[nodiscard]] f32x2 GetScrollDelta(const u32 button)
        {
            switch (button)
            {
                case SCROLL_UP_BUTTON:   return { 0.0f, 1.0f };
                case SCROLL_DOWN_BUTTON:   return { 0.0f, -1.0f };
                case SCROLL_LEFT_BUTTON:   return { -1.0f, 0.0f };
                case SCROLL_RIGHT_BUTTON:   return { 1.0f, 0.0f };
                default:        return { 0.0f, 0.0f };
            }
        }
    }

    /* --- CONSTRUCTORS --- */

    WindowResult X11WindowManager::CreateWindow(const WindowCreateInfo& createInfo, std::unique_ptr<Window>& outWindow) const
    {
        if (const WindowResult result = WindowManager::CreateWindow(createInfo, outWindow); result != WindowResult::Success)
            return result;

        // NOTE: Windows are managed by the window manager (no override redirect), which is what provides decorations, focus handling, and the ability to move, resize, maximize and minimize them
        XSetWindowAttributes setAttributes = { 0 };

        // Window has no background for the server to paint, so it only shows once something is presented to it, the same way as on Wayland
        setAttributes.background_pixmap = None;
        setAttributes.event_mask = StructureNotifyMask | KeyPressMask | KeyReleaseMask | PointerMotionMask | ButtonPressMask | ButtonReleaseMask | ExposureMask | FocusChangeMask | VisibilityChangeMask | EnterWindowMask | LeaveWindowMask | PropertyChangeMask;

        // Window is created with its physical size, which is its logical size scaled by the scale of the desktop
        const u32x2 physicalSize = x11Context.GetPhysicalSize({ createInfo.dimensions.width, createInfo.dimensions.height });

        // Create window
        const XID window = XCreateWindow(
            x11Context.GetDisplay(), x11Context.GetRootWindow(), 0, 0,
            physicalSize.x, physicalSize.y, 0, DefaultDepth(x11Context.GetDisplay(), x11Context.GetScreen()),
            InputOutput, DefaultVisual(x11Context.GetDisplay(), x11Context.GetScreen()), CWBackPixmap | CWBorderPixel | CWEventMask, &setAttributes
        );

        // Set window manager protocols
        std::array<Atom, 2> protocols = { x11Context.GetAtom(AtomType::WM_DELETE_WINDOW), x11Context.GetAtom(AtomType::NET_WM_PING) };
        XSetWMProtocols(x11Context.GetDisplay(), window, protocols.data(), protocols.size());

        // Set the process ID
        pid_t processID = getpid();
        XChangeProperty(x11Context.GetDisplay(), window, x11Context.GetAtom(AtomType::NET_WM_PID), XA_CARDINAL, 32, PropModeReplace, reinterpret_cast<u8*>(&processID), 1);

        // If window supports typing and the normal type, assign it
        if (x11Context.GetAtom(AtomType::NET_WM_WINDOW_TYPE) && x11Context.GetAtom(AtomType::NET_WM_WINDOW_TYPE_NORMAL))
        {
            Atom type = x11Context.GetAtom(AtomType::NET_WM_WINDOW_TYPE_NORMAL);
            XChangeProperty(x11Context.GetDisplay(), window, x11Context.GetAtom(AtomType::NET_WM_WINDOW_TYPE), XA_ATOM, 32, PropModeReplace, reinterpret_cast<u8*>(&type), 1);
        }

        // Set window manager hints
        {
            const std::unique_ptr<XWMHints, std::function<void(void*)>> windowManagerHints = { XAllocWMHints(), XFree };
            windowManagerHints->flags = StateHint;
            windowManagerHints->initial_state = NormalState;
            XSetWMHints(x11Context.GetDisplay(), window, windowManagerHints.get());
        }

        // Set class hint
        {
            const std::unique_ptr<XClassHint, std::function<void(void*)>> classHint = { XAllocClassHint(), XFree };
            char instanceName[12 + 1] = "SierraEngine";
            classHint->res_name = instanceName;
            XSetClassHint(x11Context.GetDisplay(), window, classHint.get());
        }

        XFlush(x11Context.GetDisplay());

        // NOTE: Size hints, title and the state the window is shown in are applied by the window itself, before it gets mapped
        outWindow = std::make_unique<X11Window>(x11Context, window, createInfo);
        return WindowResult::Success;
    }

    X11Window::X11Window(X11Context& givenX11Context, const XID givenWindow, const WindowCreateInfo& createInfo)
        : x11Context(givenX11Context), window(givenWindow),
            inputManager(givenX11Context.GetXkbExtension()), cursorManager(givenX11Context, givenWindow, givenX11Context.GetPhysicalSize(u32x2(createInfo.dimensions.width, createInfo.dimensions.height))),
            title(createInfo.title), resizable(createInfo.resizable), size(givenX11Context.GetPhysicalSize(u32x2(createInfo.dimensions.width, createInfo.dimensions.height)))
    {
        Display* const display = givenX11Context.GetDisplay();

        SetSizeHints(size);
        ApplyTitle();

        // Maximized state is requested before mapping, so that the window manager applies it, when it manages the window
        const bool maximizeRequested = createInfo.maximize && resizable;
        if (maximizeRequested && IsWindowStateSupported())
        {
            const std::array<Atom, 2> states = { givenX11Context.GetAtom(AtomType::NET_WM_STATE_MAXIMIZED_VERT), givenX11Context.GetAtom(AtomType::NET_WM_STATE_MAXIMIZED_HORZ) };
            XChangeProperty(display, givenWindow, givenX11Context.GetAtom(AtomType::NET_WM_STATE), XA_ATOM, 32, PropModeReplace, reinterpret_cast<const u8*>(states.data()), static_cast<int>(states.size()));
        }

        // Decorations are announced by the window manager through a property, which is read whenever it changes
        ReadFrameExtents();
        if (givenX11Context.GetAtom(AtomType::NET_REQUEST_FRAME_EXTENTS)) givenX11Context.RegisterWindowEvent(givenWindow, givenX11Context.GetAtom(AtomType::NET_REQUEST_FRAME_EXTENTS));

        // Events are routed to this instance from now on, which is done before mapping, so that none of them are missed
        XSaveContext(display, givenWindow, givenX11Context.GetContext(), reinterpret_cast<XPointer>(this));

        // NOTE: Window is only mapped upon its first update (which follows the first frame presented to it), so it never shows without content, the same way as on Wayland
        XFlush(display);

        // Without a window manager there is nothing to apply the maximized state, so the window covers its screen itself
        if (maximizeRequested && !IsWindowStateSupported()) Maximize();

        minimized = ReadMinimized();
        if (IsWindowStateSupported()) maximized = ReadMaximized();
        lastPosition = QueryPosition();
    }

    /* --- POLLING METHODS --- */

    void X11Window::Update()
    {
        if (closed) return;

        // Something has now been presented to the window, so it can be shown, unless it has been shown or hidden explicitly before that
        if (mapPending) Show();

        // State of the current frame becomes that of the last one before events are read, so that changes, which happen in between two updates, are compared against it
        inputManager.Update();
        cursorManager.Update();

        // Events are read here as well, so the state of the window stays current, even while it is being waited on (such as while it is minimized)
        x11Context.Update();
    }

    void X11Window::Minimize()
    {
        if (closed) return;

        // Result is reported through the state of the window, once the window manager has changed it
        XIconifyWindow(x11Context.GetDisplay(), window, x11Context.GetScreen());
        XFlush(x11Context.GetDisplay());
    }

    void X11Window::Maximize()
    {
        if (closed || !resizable) return;

        Display* const display = x11Context.GetDisplay();
        if (IsWindowStateSupported())
        {
            // Window manager resizes and moves the window itself, and the outcome is reported through the state of the window
            x11Context.RegisterWindowEvent(window, x11Context.GetAtom(AtomType::NET_WM_STATE), NET_WM_STATE_ADD, static_cast<long>(x11Context.GetAtom(AtomType::NET_WM_STATE_MAXIMIZED_VERT)), static_cast<long>(x11Context.GetAtom(AtomType::NET_WM_STATE_MAXIMIZED_HORZ)), SOURCE_APPLICATION);
        }
        else
        {
            // Nothing else remembers where the window was, so that is saved here, for it to be restored to later
            if (!maximized)
            {
                unmaximizedPosition = QueryPosition();
                unmaximizedSize = size;
            }

            const X11Screen& screen = x11Context.GetWindowScreen(window);
            const i32x2 physicalOrigin = x11Context.GetPhysicalPosition(screen.GetWorkAreaOrigin());
            const u32x2 physicalSize = x11Context.GetPhysicalSize({ screen.GetWorkAreaWidth(), screen.GetWorkAreaHeight() });
            XMoveResizeWindow(display, window, physicalOrigin.x, physicalOrigin.y, physicalSize.x, physicalSize.y);

            // Nothing else reports the state of such a window, so it is the state set here
            if (!maximized)
            {
                maximized = true;
                GetWindowMaximizeDispatcher().DispatchEvent();
            }
        }

        XFlush(display);
    }

    void X11Window::Restore()
    {
        if (closed) return;

        Display* const display = x11Context.GetDisplay();
        if (minimized)
        {
            // Mapping a minimized window is what asks the window manager to bring it back
            XMapWindow(display, window);
        }
        else if (maximized)
        {
            if (IsWindowStateSupported())
            {
                // Window manager returns the window to its previous geometry itself, and the outcome is reported through the state of the window
                x11Context.RegisterWindowEvent(window, x11Context.GetAtom(AtomType::NET_WM_STATE), NET_WM_STATE_REMOVE, static_cast<long>(x11Context.GetAtom(AtomType::NET_WM_STATE_MAXIMIZED_VERT)), static_cast<long>(x11Context.GetAtom(AtomType::NET_WM_STATE_MAXIMIZED_HORZ)), SOURCE_APPLICATION);
            }
            else
            {
                XMoveResizeWindow(display, window, unmaximizedPosition.x, unmaximizedPosition.y, unmaximizedSize.x, unmaximizedSize.y);
                maximized = false;
            }
        }

        XFlush(display);
    }

    void X11Window::Show()
    {
        if (closed) return;
        mapPending = false;

        XMapWindow(x11Context.GetDisplay(), window);
        XFlush(x11Context.GetDisplay());
    }

    void X11Window::Hide()
    {
        if (closed) return;
        mapPending = false;

        XUnmapWindow(x11Context.GetDisplay(), window);
        XFlush(x11Context.GetDisplay());
    }

    void X11Window::RequestFocus(const WindowFocusRequestType requestType)
    {
        if (closed || focused) return;

        // Window manager highlights the window (such as in the taskbar), without taking focus away from the user
        if (x11Context.GetAtom(AtomType::NET_WM_STATE) != None && x11Context.GetAtom(AtomType::NET_WM_STATE_DEMANDS_ATTENTION) != None)
        {
            x11Context.RegisterWindowEvent(window, x11Context.GetAtom(AtomType::NET_WM_STATE), NET_WM_STATE_ADD, static_cast<long>(x11Context.GetAtom(AtomType::NET_WM_STATE_DEMANDS_ATTENTION)), 0, SOURCE_APPLICATION);
        }

        // Critical requests are also marked as urgent, which window managers keep signaling (such as by flashing), until the window is focused
        if (requestType == WindowFocusRequestType::Critical) SetUrgencyHint(true);

        attentionRequested = true;
        XFlush(x11Context.GetDisplay());
    }

    void X11Window::Focus()
    {
        if (closed) return;

        Display* const display = x11Context.GetDisplay();
        if (x11Context.GetAtom(AtomType::NET_ACTIVE_WINDOW))
        {
            // Window manager activates the window, which also raises it and gives it keyboard focus
            x11Context.RegisterWindowEvent(window, x11Context.GetAtom(AtomType::NET_ACTIVE_WINDOW), SOURCE_APPLICATION, CurrentTime, 0, 0);
        }
        else if (mapped)
        {
            XRaiseWindow(display, window);
            XSetInputFocus(display, window, RevertToParent, CurrentTime);
        }

        XFlush(display);
    }

    void X11Window::Close()
    {
        if (closed) return;

        Destroy();
        GetWindowCloseDispatcher().DispatchEvent();
    }

    /* --- SETTER METHODS --- */

    void X11Window::SetTitle(const std::string_view newTitle)
    {
        title = newTitle;
        if (!closed) ApplyTitle();
    }

    void X11Window::SetPosition(const i32x2 position)
    {
        if (closed) return;

        // Position is that of the window's frame, so the decorations around the content are taken into account
        const i32x2 physicalPosition = x11Context.GetPhysicalPosition(position);
        XMoveWindow(x11Context.GetDisplay(), window, physicalPosition.x + extents.x, physicalPosition.y + extents.z);
        XFlush(x11Context.GetDisplay());
    }

    void X11Window::SetSize(const Dimensions2D newSize)
    {
        if (closed) return;

        const u32x2 clampedSize = glm::max(u32x2(newSize.width, newSize.height), u32x2(1, 1));
        const u32x2 physicalSize = x11Context.GetPhysicalSize(clampedSize);
        SetSizeHints(physicalSize);

        XResizeWindow(x11Context.GetDisplay(), window, physicalSize.x, physicalSize.y);
        XFlush(x11Context.GetDisplay());
    }

    void X11Window::SetSizeLimits(const Dimensions2D newMinimumSize, const Dimensions2D newMaximumSize)
    {
        // NOTE: A limit of zero stands for no limit along that axis
        minimumSize = { newMinimumSize.width, newMinimumSize.height };
        maximumSize = { newMaximumSize.width, newMaximumSize.height };
        if (closed) return;

        SetSizeHints(size);

        // Window managers only have to respect limits, once the window gets resized, so it is brought within them right away
        if (resizable && !maximized)
        {
            if (const u32x2 constrainedSize = GetConstrainedSize(x11Context.GetLogicalSize(size)); constrainedSize != x11Context.GetLogicalSize(size)) SetSize({ constrainedSize.x, constrainedSize.y });
        }

        XFlush(x11Context.GetDisplay());
    }

    void X11Window::SetAspectRatio(const u32 numerator, const u32 denominator)
    {
        // NOTE: A ratio of zero stands for no ratio at all
        aspectRatio = { numerator, denominator };
        if (closed) return;

        SetSizeHints(size);

        // Window is fitted to the ratio right away, the same way as on Wayland
        if (resizable && !maximized)
        {
            if (const u32x2 constrainedSize = GetConstrainedSize(x11Context.GetLogicalSize(size)); constrainedSize != x11Context.GetLogicalSize(size)) SetSize({ constrainedSize.x, constrainedSize.y });
        }

        XFlush(x11Context.GetDisplay());
    }

    void X11Window::SetOpacity(const f32 opacity)
    {
        if (closed) return;

        CARD32 value = static_cast<CARD32>(std::numeric_limits<u32>::max() * static_cast<f64>(opacity));
        XChangeProperty(x11Context.GetDisplay(), window, x11Context.GetAtom(AtomType::NET_WM_WINDOW_OPACITY), XA_CARDINAL, 32, PropModeReplace, reinterpret_cast<u8*>(&value), 1);
        XFlush(x11Context.GetDisplay());
    }

    /* --- POLLING METHODS --- */

    void X11Window::HandleX11Event(XEvent& event)
    {
        switch (event.type)
        {
            case ConfigureNotify:
            {
                // Size is reported directly, while position is relative to the root window, and has to be queried
                const u32x2 newSize = { static_cast<u32>(event.xconfigure.width), static_cast<u32>(event.xconfigure.height) };
                if (newSize != size)
                {
                    size = newSize;
                    cursorManager.SetWindowSize(size);
                    const u32x2 logicalSize = x11Context.GetLogicalSize(size);
                    GetWindowResizeDispatcher().DispatchEvent(Dimensions2D { logicalSize.x, logicalSize.y });
                }

                const i32x2 newPosition = QueryPosition();
                if (newPosition != lastPosition)
                {
                    lastPosition = newPosition;
                    GetWindowMoveDispatcher().DispatchEvent(x11Context.GetLogicalPosition(newPosition));
                }

                break;
            }
            case PropertyNotify:
            {
                if (event.xproperty.state != PropertyNewValue) break;

                const Atom atom = event.xproperty.atom;
                if (atom == x11Context.GetAtom(AtomType::WM_STATE))
                {
                    const bool nowMinimized = ReadMinimized();
                    if (nowMinimized != minimized)
                    {
                        minimized = nowMinimized;
                        if (minimized) GetWindowMinimizeDispatcher().DispatchEvent();
                    }
                }
                else if (atom == x11Context.GetAtom(AtomType::NET_WM_STATE))
                {
                    const bool nowMaximized = ReadMaximized();
                    if (nowMaximized != maximized)
                    {
                        maximized = nowMaximized;
                        if (maximized) GetWindowMaximizeDispatcher().DispatchEvent();
                    }
                }
                else if (atom == x11Context.GetAtom(AtomType::NET_FRAME_EXTENTS))
                {
                    ReadFrameExtents();
                }

                break;
            }
            case MapNotify:
            {
                mapped = true;
                break;
            }
            case UnmapNotify:
            {
                mapped = false;
                break;
            }
            case ClientMessage:
            {
                if (event.xclient.message_type != x11Context.GetAtom(AtomType::WM_PROTOCOLS)) break;

                const Atom protocol = static_cast<Atom>(event.xclient.data.l[0]);
                if (protocol == x11Context.GetAtom(AtomType::WM_DELETE_WINDOW))
                {
                    // Window is only closed, once the application has been asked to do so by the window manager
                    Close();
                }
                else if (protocol == x11Context.GetAtom(AtomType::NET_WM_PING))
                {
                    // Window manager pings windows, to see whether they still respond, and expects the ping back at the root window
                    x11Context.ReplyToRootEvent(event);
                }

                break;
            }
            case FocusIn:
            {
                // Grabs are not focus changes made by the user
                if (event.xfocus.mode == NotifyGrab || event.xfocus.mode == NotifyUngrab) break;
                if (focused) break;

                focused = true;
                cursorManager.SetFocus(true);

                // Attention, which was requested, has now been given, so the window manager is told to stop signaling it
                if (attentionRequested)
                {
                    if (x11Context.GetAtom(AtomType::NET_WM_STATE) != None && x11Context.GetAtom(AtomType::NET_WM_STATE_DEMANDS_ATTENTION) != None)
                    {
                        x11Context.RegisterWindowEvent(window, x11Context.GetAtom(AtomType::NET_WM_STATE), NET_WM_STATE_REMOVE, static_cast<long>(x11Context.GetAtom(AtomType::NET_WM_STATE_DEMANDS_ATTENTION)), 0, SOURCE_APPLICATION);
                    }

                    SetUrgencyHint(false);
                    attentionRequested = false;
                }

                GetWindowFocusDispatcher().DispatchEvent(true);
                break;
            }
            case FocusOut:
            {
                if (event.xfocus.mode == NotifyGrab || event.xfocus.mode == NotifyUngrab) break;
                if (!focused) break;

                focused = false;
                cursorManager.SetFocus(false);

                // Releases are not reported to a window, which is not focused, so keys and buttons, which were still held, would otherwise remain held
                inputManager.ReleaseKeys();
                inputManager.ReleaseMouseButtons();

                GetWindowFocusDispatcher().DispatchEvent(false);
                break;
            }
            case KeyPress:
            {
                inputManager.RegisterKeyPress(inputManager.XKeyCodeToKey(event.xkey.keycode));
                break;
            }
            case KeyRelease:
            {
                // Without detectable auto-repeat, holding a key produces a release, which is immediately followed by a press of the same key. Those are not physical releases
                if (!x11Context.GetXkbExtension().IsAutoRepeatDetectable() && QLength(GetDisplay()) > 0)
                {
                    // No human can press a key again within 20 ms, so a press that close is treated as the auto-repeat of this one
                    const XEvent nextEvent = x11Context.PeekNextEvent();
                    if (nextEvent.type == KeyPress && nextEvent.xkey.window == event.xkey.window && nextEvent.xkey.keycode == event.xkey.keycode && (nextEvent.xkey.time - event.xkey.time) < 20)
                    {
                        break;
                    }
                }

                inputManager.RegisterKeyRelease(inputManager.XKeyCodeToKey(event.xkey.keycode));
                break;
            }
            case ButtonPress:
            {
                if (IsScrollButton(event.xbutton.button))
                {
                    inputManager.RegisterMouseScroll(GetScrollDelta(event.xbutton.button));
                    break;
                }

                inputManager.RegisterMouseButtonPress(inputManager.XButtonToMouseButton(event.xbutton.button));
                break;
            }
            case ButtonRelease:
            {
                if (IsScrollButton(event.xbutton.button)) break;

                inputManager.RegisterMouseButtonRelease(inputManager.XButtonToMouseButton(event.xbutton.button));
                break;
            }
            case MotionNotify:
            {
                cursorManager.RegisterServerCursorMove({ event.xmotion.x, event.xmotion.y });
                break;
            }
            default:
            {
                break;
            }
        }
    }

    /* --- GETTER METHODS --- */

    std::string X11Window::GetTitle() const
    {
        return title;
    }

    i32x2 X11Window::GetPosition() const
    {
        if (closed) return { 0, 0 };
        return x11Context.GetLogicalPosition(QueryPosition());
    }

    Dimensions2D X11Window::GetDimensions() const
    {
        const u32x2 logicalSize = x11Context.GetLogicalSize(size);
        return { logicalSize.x, logicalSize.y };
    }

    Dimensions2D X11Window::GetFramebufferDimensions() const
    {
        // Framebuffer is the content of the window in physical pixels, which is what the server reports
        return { size.x, size.y };
    }

    f32 X11Window::GetScaling() const
    {
        // X11 has no scale of its own per window, so it is that of the desktop
        return x11Context.GetScaling();
    }

    f32 X11Window::GetOpacity() const
    {
        if (closed) return 1.0f;

        f32 opacity = 1.0f;
        u8* data = nullptr;
        if (x11Context.GetWindowProperty(window, x11Context.GetAtom(AtomType::NET_WM_WINDOW_OPACITY), XA_CARDINAL, &data) > 0)
        {
            opacity = static_cast<f32>(static_cast<f64>(*reinterpret_cast<const unsigned long*>(data)) / static_cast<f64>(std::numeric_limits<u32>::max()));
        }
        if (data != nullptr) XFree(data);

        return opacity;
    }

    bool X11Window::IsClosed() const
    {
        return closed;
    }

    bool X11Window::IsMinimized() const
    {
        return minimized;
    }

    bool X11Window::IsMaximized() const
    {
        return maximized;
    }

    bool X11Window::IsFocused() const
    {
        return focused;
    }

    bool X11Window::IsVisible() const
    {
        return mapped;
    }

    bool X11Window::IsTransparent() const
    {
        // Windows are created with an opaque visual, so they can never be transparent
        return false;
    }

    /* --- DESTRUCTOR --- */

    X11Window::~X11Window()
    {
        if (!closed) Destroy();
    }

    /* --- PRIVATE METHODS --- */

    void X11Window::SetSizeHints(const u32x2 fixedSize) const
    {
        const std::unique_ptr<XSizeHints, std::function<void(void*)>> sizeHints = { XAllocSizeHints(), XFree };
        sizeHints->flags = PWinGravity;

        // Static gravity keeps the content in place, when the window manager adds its decorations around it
        sizeHints->win_gravity = StaticGravity;

        // Windows, which are not resizable, are fixed to their size, which the window manager has to respect
        if (!resizable)
        {
            sizeHints->flags |= PMinSize | PMaxSize;
            sizeHints->min_width = sizeHints->max_width = static_cast<int>(fixedSize.x);
            sizeHints->min_height = sizeHints->max_height = static_cast<int>(fixedSize.y);
        }
        else
        {
            if (minimumSize.x != 0 || minimumSize.y != 0)
            {
                const u32x2 physicalMinimumSize = x11Context.GetPhysicalSize(minimumSize);

                sizeHints->flags |= PMinSize;
                sizeHints->min_width = static_cast<int>(physicalMinimumSize.x);
                sizeHints->min_height = static_cast<int>(physicalMinimumSize.y);
            }

            if (maximumSize.x != 0 || maximumSize.y != 0)
            {
                const u32x2 physicalMaximumSize = x11Context.GetPhysicalSize(maximumSize);

                sizeHints->flags |= PMaxSize;
                sizeHints->max_width = maximumSize.x != 0 ? static_cast<int>(physicalMaximumSize.x) : MAXIMUM_WINDOW_EXTENT;
                sizeHints->max_height = maximumSize.y != 0 ? static_cast<int>(physicalMaximumSize.y) : MAXIMUM_WINDOW_EXTENT;
            }

            if (aspectRatio.x != 0 && aspectRatio.y != 0)
            {
                sizeHints->flags |= PAspect;
                sizeHints->min_aspect.x = sizeHints->max_aspect.x = static_cast<int>(aspectRatio.x);
                sizeHints->min_aspect.y = sizeHints->max_aspect.y = static_cast<int>(aspectRatio.y);
            }
        }

        XSetWMNormalHints(x11Context.GetDisplay(), window, sizeHints.get());
    }

    void X11Window::SetUrgencyHint(const bool urgent) const
    {
        Display* const display = x11Context.GetDisplay();

        // Other hints, which may already be set, are kept as they are
        std::unique_ptr<XWMHints, std::function<void(void*)>> hints = { XGetWMHints(display, window), XFree };
        if (hints == nullptr) hints.reset(XAllocWMHints());
        if (hints == nullptr) return;

        if (urgent) hints->flags |= XUrgencyHint;
        else hints->flags &= ~XUrgencyHint;

        XSetWMHints(display, window, hints.get());
    }

    void X11Window::ApplyTitle() const
    {
        Display* const display = x11Context.GetDisplay();
        XStoreName(display, window, title.c_str());

        // Window managers prefer the UTF-8 title, which is what allows non-ASCII titles to be displayed
        XChangeProperty(display, window, x11Context.GetAtom(AtomType::NET_WM_NAME), XInternAtom(display, "UTF8_STRING", False), 8, PropModeReplace, reinterpret_cast<const u8*>(title.data()), static_cast<int>(title.size()));
        XFlush(display);
    }

    void X11Window::ReadFrameExtents()
    {
        if (x11Context.GetAtom(AtomType::NET_FRAME_EXTENTS) == None) return;

        u8* data = nullptr;
        if (x11Context.GetWindowProperty(window, x11Context.GetAtom(AtomType::NET_FRAME_EXTENTS), XA_CARDINAL, &data) == 4)
        {
            const unsigned long* const values = reinterpret_cast<const unsigned long*>(data);
            extents = { static_cast<i32>(values[0]), static_cast<i32>(values[1]), static_cast<i32>(values[2]), static_cast<i32>(values[3]) };
        }
        if (data != nullptr) XFree(data);
    }

    bool X11Window::ReadMinimized() const
    {
        // WM_STATE is maintained by the window manager, and starts with the state of the window
        u8* data = nullptr;
        bool iconic = false;
        if (x11Context.GetWindowProperty(window, x11Context.GetAtom(AtomType::WM_STATE), x11Context.GetAtom(AtomType::WM_STATE), &data) >= 1)
        {
            iconic = reinterpret_cast<const unsigned long*>(data)[0] == static_cast<unsigned long>(IconicState);
        }
        if (data != nullptr) XFree(data);

        return iconic;
    }

    bool X11Window::ReadMaximized() const
    {
        if (!IsWindowStateSupported()) return false;

        u8* data = nullptr;
        const u32 stateCount = x11Context.GetWindowProperty(window, x11Context.GetAtom(AtomType::NET_WM_STATE), XA_ATOM, &data);
        const Atom* const states = reinterpret_cast<const Atom*>(data);

        // Window is only considered maximized, when it is maximized along both axes
        bool vertical = false;
        bool horizontal = false;
        for (u32 i = 0; i < stateCount; i++)
        {
            if (states[i] == x11Context.GetAtom(AtomType::NET_WM_STATE_MAXIMIZED_VERT)) vertical = true;
            else if (states[i] == x11Context.GetAtom(AtomType::NET_WM_STATE_MAXIMIZED_HORZ)) horizontal = true;
        }
        if (data != nullptr) XFree(data);

        return vertical && horizontal;
    }

    bool X11Window::IsWindowStateSupported() const
    {
        return x11Context.GetAtom(AtomType::NET_WM_STATE) != None && x11Context.GetAtom(AtomType::NET_WM_STATE_MAXIMIZED_VERT) != None && x11Context.GetAtom(AtomType::NET_WM_STATE_MAXIMIZED_HORZ) != None;
    }

    i32x2 X11Window::QueryPosition() const
    {
        int xPosition = 0;
        int yPosition = 0;
        XID child = None;
        XTranslateCoordinates(x11Context.GetDisplay(), window, x11Context.GetRootWindow(), 0, 0, &xPosition, &yPosition, &child);

        // Position of the window is that of its frame, which lies the extents of the decorations away from its content
        return { xPosition - extents.x, yPosition - extents.z };
    }

    u32x2 X11Window::GetConstrainedSize(u32x2 targetSize) const
    {
        // Ratio is matched by shrinking whichever side is too long, the same way as on Wayland
        if (aspectRatio.x != 0 && aspectRatio.y != 0 && targetSize.x != 0 && targetSize.y != 0)
        {
            const f32 currentAspectRatio = static_cast<f32>(targetSize.x) / static_cast<f32>(targetSize.y);
            const f32 targetAspectRatio = static_cast<f32>(aspectRatio.x) / static_cast<f32>(aspectRatio.y);

            if (currentAspectRatio < targetAspectRatio) targetSize.y = static_cast<u32>(static_cast<f32>(targetSize.x) / targetAspectRatio);
            else if (currentAspectRatio > targetAspectRatio) targetSize.x = static_cast<u32>(static_cast<f32>(targetSize.y) * targetAspectRatio);
        }

        // Limits take precedence over the ratio, when the two cannot both be met
        if (minimumSize.x != 0) targetSize.x = glm::max(targetSize.x, minimumSize.x);
        if (minimumSize.y != 0) targetSize.y = glm::max(targetSize.y, minimumSize.y);
        if (maximumSize.x != 0) targetSize.x = glm::min(targetSize.x, maximumSize.x);
        if (maximumSize.y != 0) targetSize.y = glm::min(targetSize.y, maximumSize.y);

        return glm::max(targetSize, u32x2(1, 1));
    }

    void X11Window::Destroy()
    {
        Display* const display = x11Context.GetDisplay();

        // Cursor is shown again, so that it is not left hidden, once the window is gone
        cursorManager.SetCursorVisibility(true);

        XDeleteContext(display, window, x11Context.GetContext());
        XDestroyWindow(display, window);
        XFlush(display);

        window = None;
        closed = true;
        mapped = false;
        focused = false;
    }

}
