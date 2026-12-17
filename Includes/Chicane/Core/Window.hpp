#pragma once

#include "Chicane/Core.hpp"
#include "Chicane/Core/Mailbox.hpp"
#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"
#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Math/Bounds/2D.hpp"
#include "Chicane/Core/Math/Vec.hpp"
#include "Chicane/Core/Window/Cursor.hpp"
#include "Chicane/Core/Window/Event.hpp"
#include "Chicane/Core/Window/Settings.hpp"
#include "Chicane/Core/Window/Type.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace Chicane
{
    using WindowEventObservable   = EventObservable<const WindowEvent&>;
    using WindowEventSubscription = EventSubscription<const WindowEvent&>;

    using WindowSizeObservable   = EventObservable<const Vec<2, std::uint32_t>&>;
    using WindowSizeSubscription = EventSubscription<const Vec<2, std::uint32_t>&>;

    using WindowBackendObservable   = EventObservable<WindowBackend>;
    using WindowBackendSubscription = EventSubscription<WindowBackend>;

    using WindowCursors = std::array<void*, static_cast<std::size_t>(WindowCursor::Count)>;

    class Instance;

    class CHICANE_CORE Window
    {
        friend class ::Chicane::Instance;

    public:
        Window();
        ~Window();

    public:
        static bool sPump();
        bool run();
        bool isOpen() const;
        bool hasInstance() const;
        // Status
        bool isFocused() const;
        bool focusesOnClick() const;
        bool isTextInputActive() const;
        bool isResizable() const;
        bool isMinimized() const;
        bool isMaximized() const;
        static Window* sFind(std::uint32_t inId);
        static Window* sGetFocused();
        static Window* sGetCurrent();
        static std::unique_ptr<Window> open(const WindowSettings& inSettings);
        std::unique_ptr<Window> spawn(const WindowSettings& inSettings);
        Window* parent() const;
        const std::vector<Window*>& children() const;
        // Lifecycle
        void init(const WindowSettings& inSettings);
        void restart();
        void requestClose();
        std::uint32_t getId() const;
        // Settings
        void setTitle(const String& inTitle);
        void setIcon(const FileSystem::Path& inPath);
        const Vec<2, std::uint32_t>& getSize() const;
        void setSize(const Vec<2, std::uint32_t>& inValue);
        void setSize(int inWidth, int inHeight);
        const Vec<2, std::uint32_t>& getPosition() const;
        void setPosition(const Vec<2, std::uint32_t>& inValue);
        void setPosition(int inX, int inY);
        std::uint32_t getDisplay() const;
        void setDisplay(std::uint32_t inIndex);
        WindowType getType() const;
        void setType(WindowType inType);
        WindowBackend getBackend() const;
        void initInstance();
        void* getInstance() const; // SDL_Window*
        void destroyInstance();
        void switchFocus();
        void raise();
        void focus();
        void blur();
        void setFocusesOnClick(bool bInValue);
        void startTextInput();
        void stopTextInput();
        WindowCursor getCursor() const;
        void setCursor(WindowCursor inValue);
        void setMouseClip(const Bounds2D& inRect, bool bEnabled);
        void enableResizing(); // Windowed and WindowedBorderless
        void disableResizing();
        void minimize();
        void maximize();
        void restore();
        void close();
        void hide();
        void setMoveHitTest(const std::function<bool(int, int)>& inHitTest);
        // Event
        WindowEventSubscription watchEvent(WindowEventSubscription::NextCallback     inNext,
                                           WindowEventSubscription::ErrorCallback    inError    = nullptr,
                                           WindowEventSubscription::CompleteCallback inComplete = nullptr);
        WindowSizeSubscription watchSize(WindowSizeSubscription::NextCallback     inNext,
                                         WindowSizeSubscription::ErrorCallback    inError    = nullptr,
                                         WindowSizeSubscription::CompleteCallback inComplete = nullptr);
        WindowBackendSubscription watchBackend(WindowBackendSubscription::NextCallback     inNext,
                                               WindowBackendSubscription::ErrorCallback    inError    = nullptr,
                                               WindowBackendSubscription::CompleteCallback inComplete = nullptr);

    protected:
        void setBackend(WindowBackend inBackend);

    private:
        bool hidesCursor() const;
        // Settings
        void refreshSize();
        void refreshPosition();
        void applyMoveHitTest();
        void maximizeToDisplay();
        // Helpers
        void emmitWarning(const String& inMessage);
        void emmitError(const String& inMessage);
        void setRelativeMouse(bool bInShouldCapture);
        void applyRelativeMouse(bool bInShouldCapture);
        void applyMouseClip(const Bounds2D& inRect, bool bEnabled);
        void drainWorker();
        void registerInstance();
        void unregisterInstance();
        void handleEvent(const void* inEvent);
        void detachFromParent();

    private:
        bool                           m_bIsFocused;
        bool                           m_bFocusesOnClick;
        bool                           m_bMouseClipped;
        bool                           m_bWantsClose;
        bool                           m_bIsResizable;
        bool                           m_bIsMinimized;
        bool                           m_bIsFillMaximized;
        Window*                        m_parent;
        std::vector<Window*>           m_children;
        void*                          m_instance;
        std::uint32_t                  m_id;
        WindowSettings                 m_settings;
        Bounds2D                       m_mouseClip;
        int                            m_restoreX;
        int                            m_restoreY;
        int                            m_restoreWidth;
        int                            m_restoreHeight;
        std::function<bool(int, int)>  m_moveHitTest;
        WindowCursor                   m_cursor;
        WindowCursors                  m_cursors;
        Mailbox<std::function<void()>> m_worker;
        WindowEventObservable          m_eventObservable;
        WindowSizeObservable           m_sizeObservable;
        WindowBackendObservable        m_backendObservable;
    };
}