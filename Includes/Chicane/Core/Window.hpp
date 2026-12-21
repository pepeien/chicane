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
#include "Chicane/Core/Window/Events.hpp"
#include "Chicane/Core/Window/Hierarchy.hpp"
#include "Chicane/Core/Window/Pointer.hpp"
#include "Chicane/Core/Window/Restore.hpp"
#include "Chicane/Core/Window/Settings.hpp"
#include "Chicane/Core/Window/Status.hpp"
#include "Chicane/Core/Window/Type.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace Chicane
{
    using WindowEventSubscription   = EventSubscription<const WindowEvent&>;
    using WindowSizeSubscription    = EventSubscription<const Vec<2, std::uint32_t>&>;
    using WindowBackendSubscription = EventSubscription<WindowBackend>;

    class Instance;

    class CHICANE_CORE Window
    {
        friend class ::Chicane::Instance;

    public:
        static bool sPump();
        static Window* sFind(std::uint32_t inId);
        static Window* sGetFocused();
        static Window* sGetCurrent();
        static std::unique_ptr<Window> open(const WindowSettings& inSettings);

    public:
        Window();
        ~Window();

    public:
        // Status
        bool isOpen() const;
        bool hasInstance() const;
        bool isFocused() const;
        bool focusesOnClick() const;
        bool isTextInputActive() const;
        bool isResizable() const;
        bool isMinimized() const;
        bool isMaximized() const;

        // Hierarchy
        std::unique_ptr<Window> spawn(const WindowSettings& inSettings);
        Window* parent() const;
        const std::vector<Window*>& children() const;

        // Lifecycle
        void init(const WindowSettings& inSettings);
        bool run();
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
        void centralize();
        std::uint32_t getDisplay() const;
        void setDisplay(std::uint32_t inIndex);
        WindowType getType() const;
        void setType(WindowType inType);
        WindowBackend getBackend() const;

        // Instance
        void initInstance();
        void* getInstance() const; // SDL_Window*
        void destroyInstance();

        // Focus
        void switchFocus();
        void raise();
        void focus();
        void blur();
        void setFocusesOnClick(bool bInValue);

        // Input
        void startTextInput();
        void stopTextInput();
        WindowCursor getCursor() const;
        void setCursor(WindowCursor inValue);
        void setMouseClip(const Bounds2D& inRect, bool bInEnabled);

        // State
        void enableResizing(); // Windowed and WindowedBorderless
        void disableResizing();
        void minimize();
        void maximize();
        void restore();
        void close();
        void hide();
        void setMoveHitTest(const std::function<bool(int, int)>& inHitTest);

        // Event
        WindowEventSubscription watchEvent(
            WindowEventSubscription::NextCallback     inNext,
            WindowEventSubscription::ErrorCallback    inError    = nullptr,
            WindowEventSubscription::CompleteCallback inComplete = nullptr
        );
        WindowSizeSubscription watchSize(
            WindowSizeSubscription::NextCallback     inNext,
            WindowSizeSubscription::ErrorCallback    inError    = nullptr,
            WindowSizeSubscription::CompleteCallback inComplete = nullptr
        );
        WindowBackendSubscription watchBackend(
            WindowBackendSubscription::NextCallback     inNext,
            WindowBackendSubscription::ErrorCallback    inError    = nullptr,
            WindowBackendSubscription::CompleteCallback inComplete = nullptr
        );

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
        void applyMouseClip(const Bounds2D& inRect, bool bInEnabled);
        void drainWorker();
        void registerInstance();
        void unregisterInstance();
        void handleEvent(const void* inEvent);
        void detachFromParent();
        bool hasStatus(WindowStatus inFlag) const;
        void setStatus(WindowStatus inFlag, bool bInIsEnabled);

    private:
        // Status
        WindowStatus                   m_status;

        // Hierarchy
        WindowHierarchy                m_hierarchy;

        // Instance
        void*                          m_instance;
        std::uint32_t                  m_id;

        // Settings
        WindowSettings                 m_settings;

        // Restore
        WindowRestore                  m_restore;

        // Pointer
        WindowPointer                  m_pointer;

        // Move
        std::function<bool(int, int)>  m_moveHitTest;

        // Worker
        Mailbox<std::function<void()>> m_worker;

        // Event
        WindowEvents                   m_events;
    };
}
