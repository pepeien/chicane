#include "Chicane/Core/Window.hpp"

#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <unordered_map>

#include "Chicane/Core/Image.hpp"
#include "Chicane/Core/Input/Device/Event.hpp"
#include "Chicane/Core/Input/Gamepad/Button/Event.hpp"
#include "Chicane/Core/Input/Gamepad/Motion/Event.hpp"
#include "Chicane/Core/Input/Keyboard/Event.hpp"
#include "Chicane/Core/Input/Mouse/Button/Event.hpp"
#include "Chicane/Core/Input/Text/Event.hpp"
#include "Chicane/Core/Input/Mouse/Motion/Event.hpp"
#include "Chicane/Core/Input/Mouse/Wheel/Event.hpp"
#include "Chicane/Core/Log.hpp"
#include "Chicane/Core/Tracer.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    static inline const Vec<2, std::uint32_t> VEC2_ZERO(0);
    static constexpr int                      DEFAULT_WINDOW_WIDTH  = 1200;
    static constexpr int                      DEFAULT_WINDOW_HEIGHT = 800;

    static std::unordered_map<std::uint32_t, Window*> g_windows;
    static Window*                                    g_current    = nullptr;
    static int                                        g_userCount  = 0;
    static bool                                       g_bWantsQuit = false;

    static std::uint32_t resolveDisplayIndex(std::uint32_t inIndex)
    {
        return inIndex == WindowSettings::DEFAULT_DISPLAY ? 0 : inIndex;
    }

    static SDL_DisplayID displayIdAt(std::uint32_t inIndex)
    {
        int            displayCount = 0;
        SDL_DisplayID* displays     = SDL_GetDisplays(&displayCount);

        if (!displays || displayCount <= 0)
        {
            return 0;
        }

        const int           index = std::min(static_cast<int>(resolveDisplayIndex(inIndex)), displayCount - 1);
        const SDL_DisplayID id    = displays[index];

        SDL_free(displays);

        return id;
    }

    static std::uint32_t indexOfDisplay(SDL_DisplayID inId)
    {
        int            displayCount = 0;
        SDL_DisplayID* displays     = SDL_GetDisplays(&displayCount);

        if (!displays || displayCount <= 0)
        {
            return 0;
        }

        std::uint32_t index = 0;

        for (int i = 0; i < displayCount; ++i)
        {
            if (displays[i] == inId)
            {
                index = static_cast<std::uint32_t>(i);

                break;
            }
        }

        SDL_free(displays);

        return index;
    }

    static void displayPlacement(std::uint32_t inIndex, const Vec<2, std::uint32_t>& inPosition, int& outX, int& outY)
    {
        const SDL_DisplayID display = displayIdAt(inIndex);

        if (inPosition.x == 0 && inPosition.y == 0)
        {
            outX = SDL_WINDOWPOS_CENTERED_DISPLAY(display);
            outY = SDL_WINDOWPOS_CENTERED_DISPLAY(display);

            return;
        }

        SDL_Rect bounds = {};

        if (!SDL_GetDisplayBounds(display, &bounds))
        {
            outX = static_cast<int>(inPosition.x);
            outY = static_cast<int>(inPosition.y);

            return;
        }

        outX = bounds.x + static_cast<int>(inPosition.x);
        outY = bounds.y + static_cast<int>(inPosition.y);
    }

    Window* Window::sFind(std::uint32_t inId)
    {
        const std::unordered_map<std::uint32_t, Window*>::iterator found = g_windows.find(inId);

        if (found == g_windows.end())
        {
            return nullptr;
        }

        return found->second;
    }

    Window* Window::sGetFocused()
    {
        SDL_Window* focused = SDL_GetKeyboardFocus();

        if (!focused)
        {
            focused = SDL_GetMouseFocus();
        }

        if (!focused)
        {
            return nullptr;
        }

        return sFind(static_cast<std::uint32_t>(SDL_GetWindowID(focused)));
    }

    Window* Window::sGetCurrent()
    {
        if (Window* focused = sGetFocused())
        {
            return focused;
        }

        return g_current;
    }

    bool Window::sPump()
    {
        for (std::pair<const std::uint32_t, Window*>& entry : g_windows)
        {
            if (entry.second)
            {
                entry.second->drainWorker();
            }
        }

        SDL_Event data = {};

        while (SDL_PollEvent(&data))
        {
            if (data.type == SDL_EVENT_QUIT)
            {
                g_bWantsQuit = true;

                for (std::pair<const std::uint32_t, Window*>& entry : g_windows)
                {
                    if (entry.second)
                    {
                        entry.second->requestClose();
                    }
                }

                continue;
            }

            Window* target = nullptr;

            if (SDL_Window* sdlWindow = SDL_GetWindowFromEvent(&data))
            {
                target = sFind(static_cast<std::uint32_t>(SDL_GetWindowID(sdlWindow)));
            }

            if (!target)
            {
                target = sGetFocused();
            }

            if (!target)
            {
                target = g_current;
            }

            if (target)
            {
                target->handleEvent(&data);
            }
        }

        for (std::pair<const std::uint32_t, Window*>& entry : g_windows)
        {
            if (entry.second)
            {
                entry.second->drainWorker();
            }
        }

        return !g_bWantsQuit;
    }

    std::unique_ptr<Window> Window::open(const WindowSettings& inSettings)
    {
        std::unique_ptr<Window> window = std::make_unique<Window>();

        window->init(inSettings);

        return window;
    }

    Window::Window()
        : m_status(WindowStatus::FocusesOnClick | WindowStatus::Resizable),
          m_hierarchy(),
          m_instance(nullptr),
          m_id(0),
          m_settings({}),
          m_restore(),
          m_pointer(),
          m_moveHitTest(nullptr),
          m_events()
    {
        if (g_userCount == 0)
        {
            SDL_SetHint(SDL_HINT_JOYSTICK_GAMEINPUT, "0");
            SDL_SetHint(SDL_HINT_JOYSTICK_GAMEINPUT_RAW, "0");
            SDL_SetHint(SDL_HINT_WINDOWS_GAMEINPUT, "0");

            SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");

            SDL_InitFlags initFlags = 0;
            initFlags |= SDL_INIT_GAMEPAD;
            initFlags |= SDL_INIT_HAPTIC;
            initFlags |= SDL_INIT_VIDEO;

            if (!SDL_Init(initFlags))
            {
                emmitError("Error initing the window");
            }
        }

        g_userCount++;

        if (!g_current)
        {
            g_current = this;
        }
    }

    Window::~Window()
    {
        std::vector<Window*> children = m_hierarchy.children;

        m_hierarchy.children.clear();

        for (Window* child : children)
        {
            if (!child)
            {
                continue;
            }

            child->m_hierarchy.parent = nullptr;

            if (child->hasInstance() && hasInstance())
            {
                SDL_SetWindowParent(static_cast<SDL_Window*>(child->m_instance), nullptr);
            }

            child->requestClose();
        }

        detachFromParent();

        unregisterInstance();

        if (g_current == this)
        {
            g_current = g_windows.empty() ? nullptr : g_windows.begin()->second;
        }

        destroyInstance();

        for (void*& cursor : m_pointer.cursors)
        {
            if (!cursor)
            {
                continue;
            }

            SDL_DestroyCursor(static_cast<SDL_Cursor*>(cursor));

            cursor = nullptr;
        }

        g_userCount--;

        if (g_userCount <= 0)
        {
            g_userCount  = 0;
            g_bWantsQuit = false;

            SDL_Quit();
        }
    }

    void Window::init(const WindowSettings& inSettings)
    {
        const bool bShouldMaximize = inSettings.size.x == 0 && inSettings.size.y == 0;

        m_settings.bIsHidden = inSettings.bIsHidden;
        m_settings.type      = inSettings.type;
        m_settings.title     = inSettings.title;
        m_settings.size      = inSettings.size;
        m_settings.position  = inSettings.position;
        m_settings.display   = resolveDisplayIndex(inSettings.display);

        setBackend(inSettings.backend);
        setTitle(inSettings.title);
        setIcon(inSettings.icon);
        setSize(inSettings.size);
        setDisplay(m_settings.display);
        setType(inSettings.type);

        if (inSettings.position.x != 0 || inSettings.position.y != 0)
        {
            int x = 0;
            int y = 0;

            displayPlacement(m_settings.display, inSettings.position, x, y);
            setPosition(x, y);
        }

        if (bShouldMaximize && inSettings.type != WindowType::Fullscreen)
        {
            maximize();
        }

        if (m_settings.bIsHidden)
        {
            hide();
        }
    }

    bool Window::run()
    {
        CH_TRACER_SCOPE_SLICE("Window", "Pump", "Input");

        drainWorker();

        if (!sPump())
        {
            return false;
        }

        drainWorker();

        return isOpen();
    }

    std::unique_ptr<Window> Window::spawn(const WindowSettings& inSettings)
    {
        WindowSettings settings = inSettings;

        if (settings.backend == WindowBackend::Undefined)
        {
            settings.backend = getBackend();
        }

        if (settings.display == WindowSettings::DEFAULT_DISPLAY)
        {
            settings.display = getDisplay();
        }

        std::unique_ptr<Window> child = std::make_unique<Window>();
        child->m_hierarchy.parent     = this;

        m_hierarchy.children.push_back(child.get());
        child->init(settings);

        return child;
    }

    Window* Window::parent() const
    {
        return m_hierarchy.parent;
    }

    const std::vector<Window*>& Window::children() const
    {
        return m_hierarchy.children;
    }

    bool Window::isOpen() const
    {
        return !hasStatus(WindowStatus::WantsClose) && hasInstance();
    }

    void Window::requestClose()
    {
        if (hasStatus(WindowStatus::WantsClose))
        {
            return;
        }

        setStatus(WindowStatus::WantsClose, true);

        const std::vector<Window*> children = m_hierarchy.children;

        for (Window* child : children)
        {
            if (child)
            {
                child->requestClose();
            }
        }
    }

    std::uint32_t Window::getId() const
    {
        return m_id;
    }

    void Window::handleEvent(const void* inEvent)
    {
        if (!inEvent)
        {
            return;
        }

        SDL_Event data = *static_cast<const SDL_Event*>(inEvent);

        // Device
        Input::DeviceEvent deviceEvent;

        // Gamepad
        Input::GamepadMotionEvent gamepadMotionEvent;
        Input::GamepadButtonEvent gamepadButtonEvent;

        // Keyboard
        Input::KeyboardEvent keyboardEvent;

        // Text
        Input::TextEvent textEvent;

        // Mouse
        Input::MouseMotionEvent mouseMotionEvent;
        Input::MouseButtonEvent mouseButtonEvent;
        Input::MouseWheelEvent  mouseWheelEvent;

        // Event
        WindowEvent event;
        event.type = (WindowEventType)data.type;
        event.data = nullptr;

        switch (event.type)
        {
        case WindowEventType::Quit:
            requestClose();

            break;

        case WindowEventType::WindowCloseRequested:
            requestClose();

            break;

        case WindowEventType::WindowFocusGained:
            g_current = this;

            break;

        case WindowEventType::WindowShown:
            refreshSize();
            refreshPosition();

            break;

        case WindowEventType::WindowExposed:
            setStatus(WindowStatus::Minimized, false);

            refreshSize();

            break;

        case WindowEventType::WindowMinimized:
            setStatus(WindowStatus::Minimized, true);

            break;

        case WindowEventType::WindowResized:
            refreshSize();

            break;

        case WindowEventType::WindowDisplayChanged:
        case WindowEventType::WindowMoved:
            refreshPosition();

            break;

        // Gamepad
        case WindowEventType::GamepadAdded:
        case WindowEventType::GamepadRemoved:
            deviceEvent = Input::DeviceEvent::sFromGamepad(&data.gdevice);
            event.data  = &deviceEvent;

            break;

        case WindowEventType::GamepadAxisMotion:
            gamepadMotionEvent = Input::GamepadMotionEvent(&data.gaxis);
            event.data         = &gamepadMotionEvent;

            break;

        case WindowEventType::GamepadButtonDown:
        case WindowEventType::GamepadButtonUp:
            gamepadButtonEvent = Input::GamepadButtonEvent(&data.gbutton);
            event.data         = &gamepadButtonEvent;

            break;

        // Keyboard
        case WindowEventType::KeyboardAdded:
        case WindowEventType::KeyboardRemoved:
            deviceEvent = Input::DeviceEvent::sFromKeyboard(&data.kdevice);
            event.data  = &deviceEvent;

            break;

        case WindowEventType::KeyDown:
        case WindowEventType::KeyUp:
            keyboardEvent = Input::KeyboardEvent(&data.key);
            event.data    = &keyboardEvent;

            if (keyboardEvent.button == Input::KeyboardButton::Escape &&
                keyboardEvent.status == Input::Status::Released && !keyboardEvent.bIsRepeating &&
                (static_cast<std::uint16_t>(keyboardEvent.modifier) &
                 static_cast<std::uint16_t>(Input::KeyboardButtonModifier::Shift)) != 0)
            {
                blur();
                setMouseClip({}, false);

                return;
            }

            break;

        case WindowEventType::TextInput:
            textEvent  = Input::TextEvent(&data.text);
            event.data = &textEvent;

            break;

        // Mouse
        case WindowEventType::MouseAdded:
        case WindowEventType::MouseRemoved:
            deviceEvent = Input::DeviceEvent::sFromMouse(&data.mdevice);
            event.data  = &deviceEvent;

            break;

        case WindowEventType::MouseMotion:
            mouseMotionEvent = Input::MouseMotionEvent(&data.motion);
            event.data       = &mouseMotionEvent;

            break;

        case WindowEventType::MouseButtonDown:
        case WindowEventType::MouseButtonUp:
            mouseButtonEvent = Input::MouseButtonEvent(&data.button);
            event.data       = &mouseButtonEvent;

            break;

        case WindowEventType::MouseWheel:
            mouseWheelEvent = Input::MouseWheelEvent(&data.wheel);
            event.data      = &mouseWheelEvent;

            break;

        default:
            break;
        }

        m_events.event.next(event);
    }

    void Window::restart()
    {
        destroyInstance();
        initInstance();

        setTitle(m_settings.title);
        setSize(m_settings.size);
        setDisplay(m_settings.display);
        setType(m_settings.type);
        setIcon(m_settings.icon);
    }

    const Vec<2, std::uint32_t>& Window::getSize() const
    {
        if (hasStatus(WindowStatus::Minimized))
        {
            return VEC2_ZERO;
        }

        return m_settings.size;
    }

    void Window::setSize(const Vec<2, std::uint32_t>& inValue)
    {
        setSize(inValue.x, inValue.y);
    }

    void Window::setSize(int inWidth, int inHeight)
    {
        if (!hasInstance())
        {
            return;
        }

        if (!SDL_SetWindowSize(static_cast<SDL_Window*>(m_instance), inWidth, inHeight))
        {
            emmitWarning("Failed to set the window size");

            return;
        }

        m_settings.size.x = inWidth;
        m_settings.size.y = inHeight;

        m_events.size.next(m_settings.size);
    }

    const Vec<2, std::uint32_t>& Window::getPosition() const
    {
        return m_settings.position;
    }

    void Window::setPosition(const Vec<2, std::uint32_t>& inValue)
    {
        setPosition(inValue.x, inValue.y);
    }

    void Window::setPosition(int inX, int inY)
    {
        if (!hasInstance())
        {
            return;
        }

        if (!SDL_SetWindowPosition(static_cast<SDL_Window*>(m_instance), inX, inY))
        {
            emmitWarning("Failed to set the window position");

            return;
        }

        m_settings.position.x = inX;
        m_settings.position.y = inY;
    }

    void Window::centralize()
    {
        setPosition(SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }

    void Window::setTitle(const String& inTitle)
    {
        if (!hasInstance())
        {
            return;
        }

        const String title = inTitle.trim();

        if (!SDL_SetWindowTitle(static_cast<SDL_Window*>(m_instance), title.toChar()))
        {
            emmitWarning("Failed to set the window title");

            return;
        }

        m_settings.title = title;
    }

    void Window::setIcon(const FileSystem::Path& inPath)
    {
        if (!hasInstance() || inPath.isEmpty())
        {
            return;
        }

        if (!FileSystem::exists(inPath))
        {
            emmitError("The window icon [ " + inPath.toString() + " ] doesn't exists");
        }

        const Image image(inPath);

        SDL_Surface* icon = SDL_CreateSurfaceFrom(
            image.getWidth(),
            image.getHeight(),
            SDL_PIXELFORMAT_RGBA32,
            image.getPixels(),
            image.getPitch()
        );

        if (!icon || !SDL_SetWindowIcon(static_cast<SDL_Window*>(m_instance), icon))
        {
            emmitWarning("Failed to set the window icon");

            if (icon)
            {
                SDL_DestroySurface(icon);
            }

            return;
        }

        m_settings.icon = inPath;

        SDL_DestroySurface(icon);
    }

    std::uint32_t Window::getDisplay() const
    {
        if (hasInstance())
        {
            const SDL_DisplayID current = SDL_GetDisplayForWindow(static_cast<SDL_Window*>(m_instance));

            if (current != 0)
            {
                return indexOfDisplay(current);
            }
        }

        return resolveDisplayIndex(m_settings.display);
    }

    void Window::setDisplay(std::uint32_t inIndex)
    {
        const std::uint32_t index   = resolveDisplayIndex(inIndex);
        const SDL_DisplayID display = displayIdAt(index);

        const SDL_DisplayMode* displaySettings = SDL_GetCurrentDisplayMode(display);

        if (!displaySettings)
        {
            emmitError("Error while setting the window display");
        }

        const std::uint32_t displayWidth  = static_cast<std::uint32_t>(displaySettings->w);
        const std::uint32_t displayHeight = static_cast<std::uint32_t>(displaySettings->h);

        const std::uint32_t defaultWidth  = static_cast<std::uint32_t>(DEFAULT_WINDOW_WIDTH);
        const std::uint32_t defaultHeight = static_cast<std::uint32_t>(DEFAULT_WINDOW_HEIGHT);

        setSize(
            std::min(m_settings.size.x == 0 ? defaultWidth : m_settings.size.x, displayWidth),
            std::min(m_settings.size.y == 0 ? defaultHeight : m_settings.size.y, displayHeight)
        );

        setPosition(SDL_WINDOWPOS_CENTERED_DISPLAY(display), SDL_WINDOWPOS_CENTERED_DISPLAY(display));

        m_settings.display = index;
    }

    WindowType Window::getType() const
    {
        return m_settings.type;
    }

    void Window::setType(WindowType inType)
    {
        if (!hasInstance())
        {
            return;
        }

        m_settings.type = inType;

        SDL_Window* window = static_cast<SDL_Window*>(m_instance);

        switch (inType)
        {
        case WindowType::Windowed:
            SDL_SetWindowFullscreen(window, false);
            SDL_SetWindowBordered(window, true);

            if (hasStatus(WindowStatus::Resizable))
            {
                enableResizing();

                break;
            }

            disableResizing();

            break;

        case WindowType::WindowedBorderless:
            SDL_SetWindowFullscreen(window, false);
            SDL_SetWindowBordered(window, false);

            if (hasStatus(WindowStatus::Resizable))
            {
                enableResizing();

                break;
            }

            disableResizing();

            break;

        case WindowType::Fullscreen:
            SDL_SetWindowFullscreen(window, true);

            disableResizing();

            break;
        }
    }

    WindowBackend Window::getBackend() const
    {
        return m_settings.backend;
    }

    void Window::setBackend(WindowBackend inBackend)
    {
        m_settings.backend = inBackend;

        const bool bHasNoInstance = static_cast<bool>(!hasInstance());

        if (bHasNoInstance)
        {
            initInstance();
        }

        if (!bHasNoInstance)
        {
            restart();
        }

        m_events.backend.next(inBackend);
    }

    bool Window::hasInstance() const
    {
        return m_instance != nullptr;
    }

    void Window::initInstance()
    {
        if (hasInstance())
        {
            return;
        }

        SDL_WindowFlags flag = 0;

        switch (m_settings.backend)
        {
#if CHICANE_OPENGL
        case WindowBackend::OpenGL:
            flag = SDL_WINDOW_OPENGL;

            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, (int)OPENGL_MAJOR_VERSION);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, (int)OPENGL_MINOR_VERSION);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
            SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

            if (IS_DEBUGGING)
            {
                SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_DEBUG_FLAG);
            }

            break;
#endif

#if CHICANE_VULKAN
        case WindowBackend::Vulkan:
            flag = SDL_WINDOW_VULKAN;

            break;
#endif

        default:
            flag = SDL_WINDOW_HIDDEN;

            break;
        };

        if (m_settings.type == WindowType::WindowedBorderless)
        {
            flag |= SDL_WINDOW_BORDERLESS;
        }

        if (hasStatus(WindowStatus::Resizable))
        {
            flag |= SDL_WINDOW_RESIZABLE;
        }

        if (m_settings.bIsHidden)
        {
            flag |= SDL_WINDOW_HIDDEN;
        }

        if (m_hierarchy.parent && m_hierarchy.parent->hasInstance())
        {
            SDL_PropertiesID properties = SDL_CreateProperties();

            SDL_SetStringProperty(properties, SDL_PROP_WINDOW_CREATE_TITLE_STRING, m_settings.title.toChar());
            SDL_SetNumberProperty(
                properties,
                SDL_PROP_WINDOW_CREATE_WIDTH_NUMBER,
                m_settings.size.x > 0 ? static_cast<Sint64>(m_settings.size.x) : 1280
            );
            SDL_SetNumberProperty(
                properties,
                SDL_PROP_WINDOW_CREATE_HEIGHT_NUMBER,
                m_settings.size.y > 0 ? static_cast<Sint64>(m_settings.size.y) : 720
            );

            int x = 0;
            int y = 0;

            displayPlacement(m_settings.display, m_settings.position, x, y);

            SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, static_cast<Sint64>(flag));
            SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_X_NUMBER, static_cast<Sint64>(x));
            SDL_SetNumberProperty(properties, SDL_PROP_WINDOW_CREATE_Y_NUMBER, static_cast<Sint64>(y));
            SDL_SetPointerProperty(properties, SDL_PROP_WINDOW_CREATE_PARENT_POINTER, m_hierarchy.parent->m_instance);

            m_instance = SDL_CreateWindowWithProperties(properties);

            SDL_DestroyProperties(properties);
        }

        if (!m_hierarchy.parent)
        {
            m_instance = SDL_CreateWindow(m_settings.title.toChar(), 0, 0, flag);
        }

        if (!m_instance)
        {
            emmitError("Error creating window");
        }

        registerInstance();

        if (m_settings.bIsHidden)
        {
            SDL_HideWindow(static_cast<SDL_Window*>(m_instance));
        }

        applyMoveHitTest();
    }

    void* Window::getInstance() const
    {
        return m_instance;
    }

    void Window::destroyInstance()
    {
        if (!hasInstance())
        {
            return;
        }

        unregisterInstance();

        SDL_DestroyWindow(static_cast<SDL_Window*>(m_instance));

        m_instance = nullptr;
        m_id       = 0;
    }

    void Window::registerInstance()
    {
        if (!hasInstance())
        {
            return;
        }

        unregisterInstance();

        m_id = static_cast<std::uint32_t>(SDL_GetWindowID(static_cast<SDL_Window*>(m_instance)));

        if (m_id == 0)
        {
            return;
        }

        g_windows[m_id] = this;
    }

    void Window::unregisterInstance()
    {
        if (m_id == 0)
        {
            return;
        }

        g_windows.erase(m_id);

        m_id = 0;
    }

    bool Window::isFocused() const
    {
        return hasStatus(WindowStatus::Focused);
    }

    void Window::raise()
    {
        if (!hasInstance())
        {
            return;
        }

        SDL_RaiseWindow(static_cast<SDL_Window*>(m_instance));
    }

    void Window::focus()
    {
        raise();
        setRelativeMouse(true);
    }

    void Window::switchFocus()
    {
        if (!hasInstance())
        {
            return;
        }

        const bool bIsFocused = static_cast<bool>(isFocused());

        if (bIsFocused)
        {
            blur();
        }

        if (!bIsFocused)
        {
            focus();
        }
    }

    void Window::blur()
    {
        setRelativeMouse(false);
    }

    bool Window::focusesOnClick() const
    {
        return hasStatus(WindowStatus::FocusesOnClick);
    }

    void Window::setFocusesOnClick(bool bInValue)
    {
        setStatus(WindowStatus::FocusesOnClick, bInValue);
    }

    void Window::setRelativeMouse(bool bInShouldCapture)
    {
        if (!hasInstance())
        {
            return;
        }

        m_worker.push([this, bInShouldCapture]() { applyRelativeMouse(bInShouldCapture); });
    }

    void Window::applyRelativeMouse(bool bInShouldCapture)
    {
        if (!hasInstance())
        {
            return;
        }

        SDL_Window* const window = static_cast<SDL_Window*>(m_instance);

        if (!SDL_SetWindowRelativeMouseMode(window, bInShouldCapture))
        {
            emmitWarning(bInShouldCapture ? "Failed to focus the window" : "Failed to blur the window");
        }

        if (!bInShouldCapture)
        {
            SDL_SetWindowMouseGrab(window, false);
            SDL_CaptureMouse(false);
        }

        setStatus(WindowStatus::Focused, bInShouldCapture && SDL_GetWindowRelativeMouseMode(window));

        if (hidesCursor())
        {
            SDL_HideCursor();

            return;
        }

        SDL_ShowCursor();
    }

    void Window::setMouseClip(const Bounds2D& inRect, bool bInEnabled)
    {
        if (!hasInstance())
        {
            return;
        }

        m_worker.push([this, inRect, bInEnabled]() { applyMouseClip(inRect, bInEnabled); });
    }

    void Window::applyMouseClip(const Bounds2D& inRect, bool bInEnabled)
    {
        if (!hasInstance())
        {
            return;
        }

        const bool bSameEnabled = static_cast<bool>(m_pointer.bMouseClipped == bInEnabled);
        const bool bSameRect    = std::lround(m_pointer.clip.left) == std::lround(inRect.left) &&
                               std::lround(m_pointer.clip.top) == std::lround(inRect.top) &&
                               std::lround(m_pointer.clip.right) == std::lround(inRect.right) &&
                               std::lround(m_pointer.clip.bottom) == std::lround(inRect.bottom);

        if (bSameEnabled && bSameRect)
        {
            if (hidesCursor())
            {
                SDL_HideCursor();
            }

            return;
        }

        m_pointer.bMouseClipped = bInEnabled;
        m_pointer.clip          = inRect;

        SDL_Window* const window = static_cast<SDL_Window*>(m_instance);

        if (!bInEnabled || inRect.isEmpty())
        {
            SDL_SetWindowMouseRect(window, nullptr);
        }
        else
        {
            SDL_Rect rect = {};
            rect.x        = static_cast<int>(std::lround(inRect.left));
            rect.y        = static_cast<int>(std::lround(inRect.top));
            rect.w        = std::max(1, static_cast<int>(std::lround(inRect.right - inRect.left)));
            rect.h        = std::max(1, static_cast<int>(std::lround(inRect.bottom - inRect.top)));
            SDL_SetWindowMouseRect(window, &rect);
        }

        if (hidesCursor())
        {
            SDL_HideCursor();

            return;
        }

        SDL_ShowCursor();
    }

    bool Window::hasStatus(WindowStatus inFlag) const
    {
        return has(m_status, inFlag);
    }

    void Window::setStatus(WindowStatus inFlag, bool bInIsEnabled)
    {
        if (bInIsEnabled)
        {
            m_status |= inFlag;

            return;
        }

        m_status &= ~inFlag;
    }

    bool Window::hidesCursor() const
    {
        return hasStatus(WindowStatus::Focused) || m_pointer.bMouseClipped;
    }

    void Window::detachFromParent()
    {
        if (!m_hierarchy.parent)
        {
            return;
        }

        std::vector<Window*>& children = m_hierarchy.parent->m_hierarchy.children;

        children.erase(std::remove(children.begin(), children.end(), this), children.end());

        m_hierarchy.parent = nullptr;
    }

    void Window::drainWorker()
    {
        for (const std::function<void()>& job : m_worker.drain())
        {
            job();
        }
    }

    bool Window::isTextInputActive() const
    {
        if (!hasInstance())
        {
            return false;
        }

        return SDL_TextInputActive(static_cast<SDL_Window*>(m_instance));
    }

    void Window::startTextInput()
    {
        if (!hasInstance())
        {
            return;
        }

        if (!SDL_StartTextInput(static_cast<SDL_Window*>(m_instance)))
        {
            emmitWarning("Failed to start text input");
        }
    }

    void Window::stopTextInput()
    {
        if (!hasInstance() || !isTextInputActive())
        {
            return;
        }

        SDL_StopTextInput(static_cast<SDL_Window*>(m_instance));
    }

    WindowCursor Window::getCursor() const
    {
        return m_pointer.cursor;
    }

    void Window::setCursor(WindowCursor inValue)
    {
        if (m_pointer.cursor == inValue)
        {
            return;
        }

        m_pointer.cursor = inValue;

        if (inValue == WindowCursor::None || hidesCursor())
        {
            SDL_HideCursor();

            return;
        }

        SDL_ShowCursor();

        const std::size_t index = static_cast<std::size_t>(inValue);

        if (index >= m_pointer.cursors.size())
        {
            return;
        }

        if (!m_pointer.cursors.at(index))
        {
            SDL_SystemCursor systemCursor = SDL_SYSTEM_CURSOR_DEFAULT;

            switch (inValue)
            {
            case WindowCursor::Pointer:
                systemCursor = SDL_SYSTEM_CURSOR_POINTER;

                break;

            case WindowCursor::Text:
                systemCursor = SDL_SYSTEM_CURSOR_TEXT;

                break;

            case WindowCursor::Crosshair:
                systemCursor = SDL_SYSTEM_CURSOR_CROSSHAIR;

                break;

            case WindowCursor::Move:
                systemCursor = SDL_SYSTEM_CURSOR_MOVE;

                break;

            case WindowCursor::NotAllowed:
                systemCursor = SDL_SYSTEM_CURSOR_NOT_ALLOWED;

                break;

            case WindowCursor::Wait:
                systemCursor = SDL_SYSTEM_CURSOR_WAIT;

                break;

            case WindowCursor::Progress:
                systemCursor = SDL_SYSTEM_CURSOR_PROGRESS;

                break;

            case WindowCursor::Grab:
                systemCursor = SDL_SYSTEM_CURSOR_GRAB;

                break;

            case WindowCursor::Grabbing:
                systemCursor = SDL_SYSTEM_CURSOR_GRABBING;

                break;

            case WindowCursor::NsResize:
                systemCursor = SDL_SYSTEM_CURSOR_NS_RESIZE;

                break;

            case WindowCursor::EwResize:
                systemCursor = SDL_SYSTEM_CURSOR_EW_RESIZE;

                break;

            case WindowCursor::NeswResize:
                systemCursor = SDL_SYSTEM_CURSOR_NESW_RESIZE;

                break;

            case WindowCursor::NwseResize:
                systemCursor = SDL_SYSTEM_CURSOR_NWSE_RESIZE;

                break;

            default:
                systemCursor = SDL_SYSTEM_CURSOR_DEFAULT;

                break;
            }

            m_pointer.cursors.at(index) = SDL_CreateSystemCursor(systemCursor);
        }

        if (m_pointer.cursors.at(index))
        {
            SDL_SetCursor(static_cast<SDL_Cursor*>(m_pointer.cursors.at(index)));
        }
    }

    bool Window::isResizable() const
    {
        return hasStatus(WindowStatus::Resizable);
    }

    void Window::enableResizing()
    {
        if (!hasInstance())
        {
            return;
        }

        if (m_settings.type != WindowType::Windowed && m_settings.type != WindowType::WindowedBorderless)
        {
            return;
        }

        if (!SDL_SetWindowResizable(static_cast<SDL_Window*>(m_instance), true))
        {
            emmitWarning("Failed to enable window resizing");

            return;
        }

        setStatus(WindowStatus::Resizable, true);
    }

    void Window::disableResizing()
    {
        if (!hasInstance())
        {
            return;
        }

        if (!SDL_SetWindowResizable(static_cast<SDL_Window*>(m_instance), false))
        {
            emmitWarning("Failed to disable window resizing");

            return;
        }

        setStatus(WindowStatus::Resizable, false);
    }

    bool Window::isMinimized() const
    {
        if (!hasInstance())
        {
            return hasStatus(WindowStatus::Minimized);
        }

        Vec<2, std::uint32_t> currentSize = getSize();

        return hasStatus(WindowStatus::Minimized) || (currentSize.x <= 0.0f || currentSize.y <= 0.0f);
    }

    void Window::minimize()
    {
        if (!hasInstance())
        {
            return;
        }

        if (!SDL_MinimizeWindow(static_cast<SDL_Window*>(m_instance)))
        {
            emmitWarning("Failed to minimize the window");
        }
    }

    bool Window::isMaximized() const
    {
        if (!hasInstance())
        {
            return false;
        }

        return hasStatus(WindowStatus::FillMaximized) ||
               (SDL_GetWindowFlags(static_cast<SDL_Window*>(m_instance)) & SDL_WINDOW_MAXIMIZED) != 0;
    }

    void Window::maximize()
    {
        if (!hasInstance())
        {
            return;
        }

        if (isMaximized())
        {
            restore();

            return;
        }

        const bool bDidMaximizeWindow = static_cast<bool>(SDL_MaximizeWindow(static_cast<SDL_Window*>(m_instance)));

        if (bDidMaximizeWindow)
        {
            SDL_SyncWindow(static_cast<SDL_Window*>(m_instance));
        }

        if (!bDidMaximizeWindow)
        {
            emmitWarning("Failed to maximize the window");
        }

        if (isMaximized())
        {
            return;
        }

        maximizeToDisplay();
    }

    void Window::restore()
    {
        if (!hasInstance())
        {
            return;
        }

        if (hasStatus(WindowStatus::FillMaximized))
        {
            setStatus(WindowStatus::FillMaximized, false);

            setPosition(m_restore.x, m_restore.y);
            setSize(m_restore.width, m_restore.height);

            return;
        }

        if (!SDL_RestoreWindow(static_cast<SDL_Window*>(m_instance)))
        {
            emmitWarning("Failed to restore the window");
        }
    }

    void Window::maximizeToDisplay()
    {
        SDL_Window*         window  = static_cast<SDL_Window*>(m_instance);
        SDL_Rect            bounds  = {};
        const SDL_DisplayID display = SDL_GetDisplayForWindow(window);

        if (!SDL_GetDisplayUsableBounds(display, &bounds) && !SDL_GetDisplayBounds(display, &bounds))
        {
            emmitWarning("Failed to read the display bounds");

            return;
        }

        setPosition(m_restore.x, m_restore.y);
        setSize(m_restore.width, m_restore.height);

        setStatus(WindowStatus::FillMaximized, true);

        setPosition(bounds.x, bounds.y);
        setSize(bounds.w, bounds.h);
    }

    void Window::hide()
    {
        if (!hasInstance())
        {
            return;
        }

        m_settings.bIsHidden = true;

        SDL_HideWindow(static_cast<SDL_Window*>(m_instance));
    }

    void Window::close()
    {
        requestClose();
    }

    void Window::setMoveHitTest(const std::function<bool(int, int)>& inHitTest)
    {
        m_moveHitTest = inHitTest;

        applyMoveHitTest();
    }

    void Window::applyMoveHitTest()
    {
        if (!hasInstance())
        {
            return;
        }

        SDL_Window* window = static_cast<SDL_Window*>(m_instance);

        if (!m_moveHitTest)
        {
            SDL_SetWindowHitTest(window, nullptr, nullptr);

            return;
        }

        if (!SDL_SetWindowHitTest(
                window,
                [](SDL_Window*, const SDL_Point* inArea, void* inData) -> SDL_HitTestResult
                {
                    Window* current = static_cast<Window*>(inData);

                    if (current->m_moveHitTest && current->m_moveHitTest(inArea->x, inArea->y))
                    {
                        return SDL_HITTEST_DRAGGABLE;
                    }

                    return SDL_HITTEST_NORMAL;
                },
                this
            ))
        {
            emmitWarning("Failed to set the window move hit test");
        }
    }

    WindowEventSubscription Window::watchEvent(
        WindowEventSubscription::NextCallback     inNext,
        WindowEventSubscription::ErrorCallback    inError,
        WindowEventSubscription::CompleteCallback inComplete
    )
    {
        return m_events.event.subscribe(inNext, inError, inComplete);
    }

    WindowSizeSubscription Window::watchSize(
        WindowSizeSubscription::NextCallback     inNext,
        WindowSizeSubscription::ErrorCallback    inError,
        WindowSizeSubscription::CompleteCallback inComplete
    )
    {
        return m_events.size.subscribe(inNext, inError, inComplete).next(m_settings.size);
    }

    WindowBackendSubscription Window::watchBackend(
        WindowBackendSubscription::NextCallback     inNext,
        WindowBackendSubscription::ErrorCallback    inError,
        WindowBackendSubscription::CompleteCallback inComplete
    )
    {
        return m_events.backend.subscribe(inNext, inError, inComplete).next(m_settings.backend);
    }

    void Window::refreshSize()
    {
        if (!hasInstance())
        {
            return;
        }

        int width  = 0;
        int height = 0;

        if (!SDL_GetWindowSize(static_cast<SDL_Window*>(m_instance), &width, &height))
        {
            emmitWarning("Failed to refresh the window size");

            return;
        }

        m_settings.size.x = width;
        m_settings.size.y = height;

        m_events.size.next(m_settings.size);
    }

    void Window::refreshPosition()
    {
        if (!hasInstance())
        {
            return;
        }

        int x = 0;
        int y = 0;

        if (!SDL_GetWindowPosition(static_cast<SDL_Window*>(m_instance), &x, &y))
        {
            emmitWarning("Failed to refresh the window position");

            return;
        }

        m_settings.position.x = x;
        m_settings.position.y = y;
    }

    void Window::emmitWarning(const String& inMessage)
    {
        if (inMessage.isEmpty())
        {
            return;
        }

        String message = inMessage.trim();

        message.append(" [%s]");

        Log::warning(message, SDL_GetError());
    }

    void Window::emmitError(const String& inMessage)
    {
        if (inMessage.isEmpty())
        {
            throw std::runtime_error(SDL_GetError());
        }

        String message = inMessage.trim();

        message.append(" [%s]");

        throw std::runtime_error(String::sSprint(message, SDL_GetError()).toChar());
    }
}