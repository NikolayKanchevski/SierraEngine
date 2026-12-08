//
// Created by Nikolay Kanchevski on 14.12.23.
//

#include "GameKitWindow.h"

namespace Sierra
{

    /* --- CONSTRUCTORS --- */

    GameKitWindow::GameKitWindow(const GameKitContext& gameKitContext, const WindowCreateInfo& createInfo)
        : Window(createInfo), gameKitContext(gameKitContext), title(createInfo.title)
    {
        window = gameKitContext.CreateWindow(OnCommand, this);
    }

    /* --- POLLING METHODS --- */

    void GameKitWindow::Update()
    {
        touchManager.Update(gameKitContext.GetApp()->inputBuffers[0]);
    }

    void GameKitWindow::Minimize()
    {
        // Not applicable
    }

    void GameKitWindow::Maximize()
    {
        // Not applicable
    }

    void GameKitWindow::Show()
    {
        // Not applicable
    }

    void GameKitWindow::Hide()
    {
        // Not applicable
    }

    void GameKitWindow::Focus()
    {
        // Not applicable
    }

    void GameKitWindow::Close()
    {
        if (closed) return;

        closed = true;
        GetWindowCloseDispatcher().DispatchEvent();

        gameKitContext.DestroyWindow(window);
        window = nullptr;
    }

    /* --- SETTER METHODS --- */

    void GameKitWindow::SetTitle(const std::string_view newTitle)
    {
        title = newTitle;
    }

    void GameKitWindow::SetPosition(const i32x2 position)
    {
        // Not applicable
    }

    void GameKitWindow::SetSize(const u32x2 size)
    {
        // Not applicable
    }

    void GameKitWindow::SetOpacity(f32 opacity)
    {
        // Not applicable
    }

    /* --- GETTER METHODS --- */

    std::string_view GameKitWindow::GetTitle() const noexcept
    {
        return title;
    }

    i32x2 GameKitWindow::GetPosition() const noexcept
    {
        return { 0, 0 };
    }
    
    u32 GameKitWindow::GetWidth() const noexcept
    {
        return ANativeWindow_getWidth(window);
    }

    u32 GameKitWindow::GetHeight() const noexcept
    {
        return ANativeWindow_getHeight(window);
    }

    u32 GameKitWindow::GetFramebufferWidth() const noexcept
    {
        return ANativeWindow_getWidth(window);
    }

    u32 GameKitWindow::GetFramebufferHeight() const noexcept
    {
        return ANativeWindow_getHeight(window);
    }

    f32 GameKitWindow::GetOpacity() const noexcept
    {
        return 1.0f;
    }

    bool GameKitWindow::IsClosed() const noexcept
    {
        return closed;
    }

    bool GameKitWindow::IsMinimized() const noexcept
    {
        return minimized;
    }

    bool GameKitWindow::IsMaximized() const noexcept
    {
        return !minimized;
    }

    bool GameKitWindow::IsFocused() const noexcept
    {
        return !minimized;
    }

    bool GameKitWindow::IsHidden() const noexcept
    {
        return minimized;
    }

    /* --- DESTRUCTOR --- */

    GameKitWindow::~GameKitWindow() noexcept
    {
        if (closed) return;

        closed = true;
        GetWindowCloseDispatcher().DispatchEvent();

        gameKitContext.DestroyWindow(window);
    }

    /* --- PRIVATE METHODS --- */

    void GameKitWindow::OnCommand(const u32 command, void* const userData)
    {
        GameKitWindow* const window = reinterpret_cast<GameKitWindow*>(userData);
        if (window == nullptr) return;

        switch (command)
        {
            case APP_CMD_GAINED_FOCUS:
            {
                window->minimized = false;
                window->GetWindowFocusDispatcher().DispatchEvent(true);
                break;
            }
            case APP_CMD_LOST_FOCUS:
            {
                window->minimized = true;
                window->GetWindowFocusDispatcher().DispatchEvent(false);
                break;
            }
            case APP_CMD_WINDOW_RESIZED:
            {
                const u32 width = static_cast<u32>(ANativeWindow_getWidth(window->window));
                const u32 height = static_cast<u32>(ANativeWindow_getHeight(window->window));
                window->GetWindowResizeDispatcher().DispatchEvent(Dimensions2D { width, height });
            }
            case APP_CMD_TOUCH_EVENT:
            {
                if (const android_input_buffer* inputBuffer = window->gameKitContext.GetCurrentInputBuffer(); inputBuffer != nullptr)
                {
                    for (size i = 0; i < inputBuffer->motionEventsCount; i++)
                    {
                        const GameActivityMotionEvent& motionEvent = inputBuffer->motionEvents[i];
                        const GameActivityPointerAxes& pointer = motionEvent.pointers[(motionEvent.action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT];

                        switch (motionEvent.action)
                        {
                            case AMOTION_EVENT_ACTION_DOWN:
                            {
                                // Create touch
                                const f32x2 position = f32x2(GameActivityPointerAxes_getX(&pointer), static_cast<f32>(window->gameKitContext.GetScreen().GetHeight()) - GameActivityPointerAxes_getY(&pointer));
                                const Touch touch = Touch({
                                    .ID = TouchID(pointer.id),
                                    .type = TouchType::Press,
                                    .tapTime = TimePoint::Now(),
                                    .force = GameActivityPointerAxes_getPressure(&pointer),
                                    .position = position
                                });

                                window->touchManager.RegisterTouchPress(touch);
                                break;
                            }
                            case AMOTION_EVENT_ACTION_MOVE:
                            {
                                const f32x2 position = f32x2(GameActivityPointerAxes_getX(&pointer), static_cast<f32>(window->gameKitContext.GetScreen().GetHeight()) - GameActivityPointerAxes_getY(&pointer));
                                window->touchManager.RegisterTouchMove(TouchID(pointer.id), position);
                                break;
                            }
                            case AMOTION_EVENT_ACTION_CANCEL:
                            case AMOTION_EVENT_ACTION_UP:
                            {
                                window->touchManager.RegisterTouchRelease(TouchID(pointer.id));
                                break;
                            }
                            default:
                            {
                                continue;
                            }
                        }
                    }
                }
            }
            case APP_CMD_DESTROY:
            {
                window->Close();
                break;
            }
            default:
            {
                break;
            }
        }
    }

}