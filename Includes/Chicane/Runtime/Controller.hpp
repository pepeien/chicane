#pragma once

#include <vector>

#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"
#include "Chicane/Core/Input/Device.hpp"
#include "Chicane/Core/Input/Device/Type.hpp"
#include "Chicane/Core/Input/Event/Events.hpp"
#include "Chicane/Core/Input/Event/Pressable.hpp"
#include "Chicane/Core/Input/Gamepad/Button.hpp"
#include "Chicane/Core/Input/Gamepad/Button/Event.hpp"
#include "Chicane/Core/Input/Gamepad/Motion/Event.hpp"
#include "Chicane/Core/Input/Keyboard/Button.hpp"
#include "Chicane/Core/Input/Keyboard/Event.hpp"
#include "Chicane/Core/Input/Mouse/Button/Event.hpp"
#include "Chicane/Core/Input/Mouse/Motion/Event.hpp"
#include "Chicane/Core/Input/Mouse/Wheel/Event.hpp"
#include "Chicane/Core/Window.hpp"
#include "Chicane/Core/Window/Event.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    class APawn;

    class CHICANE_RUNTIME Controller
    {
    public:
        using PawnObservable   = EventObservable<APawn*>;
        using PawnSubscription = EventSubscription<APawn*>;

    public:
        Controller();
        virtual ~Controller();

    protected:
        inline virtual void onActivation() { return; }
        inline virtual void onEvent(const WindowEvent& inEvent) { return; }

    public:
        bool isAttached() const;
        // Device
        bool isConnectedTo(Input::DeviceType inType, Input::DeviceID inId) const;
        bool isConnectedTo(Input::DeviceType inType) const;
        // Lifecycle
        void activate();
        void bindWindow(Window* inWindow);
        Window* getWindow() const { return m_window; }
        template <class T = APawn>
        inline const T* getPawn() const
        {
            return dynamic_cast<T*>(m_pawn);
        }
        PawnSubscription watchAttachment(PawnSubscription::NextCallback     inNext,
                                         PawnSubscription::ErrorCallback    inError    = nullptr,
                                         PawnSubscription::CompleteCallback inComplete = nullptr);
        void attachTo(APawn* inPawn);
        void pushPawn(APawn* inPawn);
        void popPawn();
        void deattach();
        void repeat();
        const Vec2& getPointer() const;
        // Mouse Events
        void bindEvent(Input::MouseMotionEventCallback inCallback);
        void bindEvent(Input::MouseButton inButton, Input::Status inStatus, Input::MouseButtonEventCallback inCallback);
        void bindEvent(Input::MouseWheelEventCallback inCallback);
        // Keyboard Events
        void bindEvent(Input::KeyboardButton inButton, Input::Status inStatus, Input::KeyboardEventCallback inCallback);
        // Controller Events
        void bindEvent(Input::GamepadMotionEventCallback inCallback);
        void bindEvent(Input::GamepadButton              inButton,
                       Input::Status                     inStatus,
                       Input::GamepadButtonEventCallback inCallback);
        void connectTo(Input::DeviceType inType, Input::DeviceID inId);
        void disconnectFrom(Input::DeviceType inType);

    private:
        // Mouse Events
        void onMouseMotionEvent(void* inEvent);
        void onMouseButtonEvent(void* inEvent);
        void onMouseWheelEvent(void* inEvent);
        // Keyboard Events
        void onKeyboardButtonEvent(void* inEvent);
        // Controller Events
        void onGamepadMotionEvent(void* inEvent);
        void onGamepadButtonEvent(void* inEvent);
        // Events
        void setupEvents();
        void clearEvents();
        void possess(APawn* inPawn);
        void releaseBuried();
        // Device
        void setupDevices();
        void setupDefaultGamepad();
        void setupDefaultKeyboard();
        void setupDefaultMouse();

    private:
        // Pawn
        APawn*                                        m_pawn;
        std::vector<APawn*>                           m_pawnStack;
        PawnObservable                                m_pawnObservable;
        // Mouse Events
        Vec2                                          m_pointer;
        Input::Events<Input::MouseMotionEvent>        m_mouseMotionEvents;
        Input::PressableEvents<Input::MouseButton>    m_mouseButtonEvents;
        Input::Events<Input::MouseWheelEvent>         m_mouseWheelEvents;
        // Keyboard Events
        Input::PressableEvents<Input::KeyboardButton> m_keyboardKeyEvents;
        // Gamepad Events
        Input::Events<Input::GamepadMotionEvent>      m_gamepadMotionEvents;
        Input::PressableEvents<Input::GamepadButton>  m_gamepadButtonEvents;
        // Device
        Input::DeviceMap                              m_devices;
        // Window
        Window*                                       m_window;
        WindowEventSubscription                       m_windowEvents;
    };
}