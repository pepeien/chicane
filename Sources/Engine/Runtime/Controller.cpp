#include "Chicane/Runtime/Controller.hpp"

#include <SDL3/SDL.h>

#include "Chicane/Runtime/Instance.hpp"
#include "Chicane/Runtime/Instance/State.hpp"
#include "Chicane/Runtime/Instance/System.hpp"
#include "Chicane/Runtime/Scene.hpp"
#include "Chicane/Runtime/Scene/Actor/Pawn.hpp"

namespace Chicane
{
    static const std::vector<String> DEFAULT_KEYBOARDS = {"Keyboard", "HID Keyboard Device (0x046d/0xc232)"};

    static bool isScenePaused(const APawn* inPawn)
    {
        if (!inPawn)
        {
            return false;
        }

        Scene* scene = inPawn->getScene();
        if (!scene)
        {
            return false;
        }

        const Instance* instance = scene->getInstance();

        return instance && instance->isState(InstanceSystem::Scene, InstanceState::Paused);
    }

    Controller::Controller()
        : m_pawn(nullptr),
          m_pawnStack(),
          m_pawnObservable({}),
          m_pointer(Vec2::sZero()),
          m_mouseMotionEvents({}),
          m_mouseWheelEvents({}),
          m_gamepadMotionEvents({}),
          m_devices({}),
          m_window(nullptr),
          m_windowEvents({})
    {
        setupEvents();
        setupDevices();
    }

    Controller::~Controller()
    {
        m_pawnStack.clear();

        if (!m_pawn)
        {
            return;
        }

        m_pawn->deattachController();
        m_pawn = nullptr;
    }

    void Controller::activate()
    {
        onActivation();
    }

    void Controller::bindWindow(Window* inWindow)
    {
        m_window = inWindow;
        setupEvents();
    }

    Controller::PawnSubscription Controller::watchAttachment(PawnSubscription::NextCallback     inNext,
                                                             PawnSubscription::ErrorCallback    inError,
                                                             PawnSubscription::CompleteCallback inComplete)
    {
        return m_pawnObservable.subscribe(inNext, inError, inComplete).next(m_pawn);
    }

    bool Controller::isAttached() const
    {
        return m_pawn != nullptr;
    }

    void Controller::attachTo(APawn* inPawn)
    {
        if (!inPawn)
        {
            m_pawnObservable.error("Pawn is null");

            return;
        }

        releaseBuried();

        if (m_pawn == inPawn)
        {
            return;
        }

        possess(inPawn);
    }

    void Controller::pushPawn(APawn* inPawn)
    {
        if (!inPawn)
        {
            m_pawnObservable.error("Pawn is null");

            return;
        }

        if (m_pawn == inPawn)
        {
            return;
        }

        if (m_pawn)
        {
            m_pawnStack.push_back(m_pawn);
        }

        possess(inPawn);
    }

    void Controller::popPawn()
    {
        if (m_pawnStack.empty())
        {
            deattach();

            return;
        }

        APawn* previous = m_pawnStack.back();
        m_pawnStack.pop_back();

        if (!previous)
        {
            deattach();

            return;
        }

        possess(previous);
    }

    void Controller::deattach()
    {
        releaseBuried();

        if (!isAttached())
        {
            m_pawnObservable.error("The controller doesn't possess a Pawn");

            return;
        }

        clearEvents();

        m_pawn->deattachController();
        m_pawn = nullptr;

        m_pawnObservable.next(nullptr);
    }

    void Controller::possess(APawn* inPawn)
    {
        clearEvents();

        if (m_pawn && m_pawn != inPawn)
        {
            m_pawn->deattachController();
        }

        if (inPawn->isControlled())
        {
            inPawn->deattachController();
        }

        inPawn->attachController(this);

        m_pawn = inPawn;

        m_pawnObservable.next(inPawn);
    }

    void Controller::releaseBuried()
    {
        while (!m_pawnStack.empty())
        {
            APawn* buried = m_pawnStack.back();
            m_pawnStack.pop_back();

            if (buried && buried->getController() == this)
            {
                buried->deattachController();
            }
        }
    }

    const Vec2& Controller::getPointer() const
    {
        return m_pointer;
    }

    void Controller::repeat()
    {
        if (!isAttached() || isScenePaused(m_pawn))
        {
            return;
        }

        m_mouseButtonEvents.repeat();
        m_keyboardKeyEvents.repeat();
        m_gamepadButtonEvents.repeat();

        m_pawn->onInput();
    }

    void Controller::bindEvent(Input::MouseMotionEventCallback inEvent)
    {
        m_mouseMotionEvents.bind(inEvent);
    }

    void Controller::bindEvent(Input::MouseButton              inButton,
                               Input::Status                   inStatus,
                               Input::MouseButtonEventCallback inEvent)
    {
        m_mouseButtonEvents.bind(inButton, inStatus, inEvent);
    }

    void Controller::bindEvent(Input::MouseWheelEventCallback inEvent)
    {
        m_mouseWheelEvents.bind(inEvent);
    }

    void Controller::bindEvent(Input::KeyboardButton        inButton,
                               Input::Status                inStatus,
                               Input::KeyboardEventCallback inEvent)
    {
        m_keyboardKeyEvents.bind(inButton, inStatus, inEvent);
    }

    void Controller::bindEvent(Input::GamepadMotionEventCallback inEvent)
    {
        m_gamepadMotionEvents.bind(inEvent);
    }

    void Controller::bindEvent(Input::GamepadButton              inButton,
                               Input::Status                     inStatus,
                               Input::GamepadButtonEventCallback inEvent)
    {
        m_gamepadButtonEvents.bind(inButton, inStatus, inEvent);
    }

    bool Controller::isConnectedTo(Input::DeviceType inType, Input::DeviceID inId) const
    {
        if (inId == 0U) // Due to SDL inconsistent id'ing of devices on events 0 usually means default
        {
            return true;
        }

        if (inType == Input::DeviceType::Keyboard || inType == Input::DeviceType::Mouse)
        {
            return true;
        }

        return isConnectedTo(inType) ? m_devices.at(inType) == inId : false;
    }

    bool Controller::isConnectedTo(Input::DeviceType inType) const
    {
        return m_devices.find(inType) != m_devices.end();
    }

    void Controller::connectTo(Input::DeviceType inType, Input::DeviceID inId)
    {
        if (isConnectedTo(inType, inId))
        {
            return;
        }

        if (inType == Input::DeviceType::Gamepad)
        {
            if (!SDL_IsGamepad(inId))
            {
                return;
            }

            if (!SDL_OpenGamepad(inId))
            {
                throw std::runtime_error(String::sSprint("Failed to open the [%d] gamepad", inId));
            }
        }

        m_devices[inType] = inId;
    }

    void Controller::disconnectFrom(Input::DeviceType inType)
    {
        if (!isConnectedTo(inType))
        {
            return;
        }

        m_devices.erase(inType);
    }

    void Controller::onMouseMotionEvent(void* inEvent)
    {
        Input::MouseMotionEvent event = *static_cast<Input::MouseMotionEvent*>(inEvent);

        if (!isConnectedTo(Input::DeviceType::Mouse, event.device))
        {
            return;
        }

        m_pointer = event.location;
        m_mouseMotionEvents.exec(event);
    }

    void Controller::onMouseButtonEvent(void* inEvent)
    {
        Input::MouseButtonEvent event = *static_cast<Input::MouseButtonEvent*>(inEvent);

        if (!isConnectedTo(Input::DeviceType::Mouse, event.device))
        {
            return;
        }

        m_pointer = event.location;
        m_mouseButtonEvents.exec(event.button, event.status);
    }

    void Controller::onMouseWheelEvent(void* inEvent)
    {
        Input::MouseWheelEvent event = *static_cast<Input::MouseWheelEvent*>(inEvent);

        if (!isConnectedTo(Input::DeviceType::Mouse, event.device))
        {
            return;
        }

        m_mouseWheelEvents.exec(event);
    }

    void Controller::onKeyboardButtonEvent(void* inEvent)
    {
        Input::KeyboardEvent event = *static_cast<Input::KeyboardEvent*>(inEvent);

        if (!isConnectedTo(Input::DeviceType::Keyboard, event.device))
        {
            return;
        }

        if (event.bIsRepeating)
        {
            return;
        }

        m_keyboardKeyEvents.exec(event.button, event.status);
    }

    void Controller::onGamepadMotionEvent(void* inEvent)
    {
        Input::GamepadMotionEvent event = *static_cast<Input::GamepadMotionEvent*>(inEvent);

        if (!isConnectedTo(Input::DeviceType::Gamepad, event.device))
        {
            return;
        }

        m_gamepadMotionEvents.exec(event);
    }

    void Controller::onGamepadButtonEvent(void* inEvent)
    {
        Input::GamepadButtonEvent event = *static_cast<Input::GamepadButtonEvent*>(inEvent);

        if (!isConnectedTo(Input::DeviceType::Gamepad, event.device))
        {
            return;
        }

        m_gamepadButtonEvents.exec(event.button, event.status);
    }

    void Controller::setupEvents()
    {
        Window* window = m_window;
        if (!window)
        {
            return;
        }

        m_windowEvents = window->watchEvent(
            [this](WindowEvent inEvent)
            {
                if (!isAttached() || isScenePaused(m_pawn))
                {
                    return;
                }

                switch (inEvent.type)
                {
                // Gamepad
                case WindowEventType::GamepadAdded:
                case WindowEventType::GamepadRemoved:
                    setupDefaultGamepad();

                    break;

                case WindowEventType::GamepadAxisMotion:
                    onGamepadMotionEvent(inEvent.data);

                    break;

                case WindowEventType::GamepadButtonDown:
                case WindowEventType::GamepadButtonUp:
                    onGamepadButtonEvent(inEvent.data);

                    break;

                // Keyboard
                case WindowEventType::KeyboardAdded:
                case WindowEventType::KeyboardRemoved:
                    setupDefaultKeyboard();

                    break;

                case WindowEventType::KeyDown:
                case WindowEventType::KeyUp:
                    onKeyboardButtonEvent(inEvent.data);

                    break;

                // Mouse
                case WindowEventType::MouseAdded:
                case WindowEventType::MouseRemoved:
                    setupDefaultMouse();

                    break;

                case WindowEventType::MouseMotion:
                    onMouseMotionEvent(inEvent.data);

                    break;

                case WindowEventType::MouseButtonDown:
                case WindowEventType::MouseButtonUp:
                    onMouseButtonEvent(inEvent.data);

                    break;

                case WindowEventType::MouseWheel:
                    onMouseWheelEvent(inEvent.data);

                    break;

                default:
                    break;
                }

                onEvent(inEvent);
            });
    }

    void Controller::clearEvents()
    {
        m_mouseMotionEvents.clear();
        m_mouseButtonEvents.clear();
        m_mouseWheelEvents.clear();

        m_keyboardKeyEvents.clear();

        m_gamepadButtonEvents.clear();
        m_gamepadMotionEvents.clear();
    }

    void Controller::setupDevices()
    {
        setupDefaultGamepad();
        setupDefaultKeyboard();
        setupDefaultMouse();
    }

    void Controller::setupDefaultGamepad()
    {
        disconnectFrom(Input::DeviceType::Gamepad);

        int             count    = 0;
        SDL_JoystickID* gamepads = SDL_GetGamepads(&count);

        if (count > 0)
        {
            connectTo(Input::DeviceType::Gamepad, *gamepads);
        }

        SDL_free(gamepads);
    }

    void Controller::setupDefaultKeyboard()
    {
        disconnectFrom(Input::DeviceType::Keyboard);

        int             count     = 0;
        SDL_KeyboardID* keyboards = SDL_GetKeyboards(&count);

        if (count > 0)
        {
            for (int i = 0; i < count; i++)
            {
                bool bIsDefault = false;
                for (const String& defaultName : DEFAULT_KEYBOARDS)
                {
                    if (defaultName.equals(SDL_GetKeyboardNameForID(keyboards[i])))
                    {
                        bIsDefault = true;

                        break;
                    }
                }

                if (bIsDefault)
                {
                    connectTo(Input::DeviceType::Keyboard, keyboards[i]);

                    break;
                }
            }
        }

        SDL_free(keyboards);
    }

    void Controller::setupDefaultMouse()
    {
        disconnectFrom(Input::DeviceType::Mouse);

        int          count = 0;
        SDL_MouseID* mice  = SDL_GetMice(&count);

        if (count > 0)
        {
            connectTo(Input::DeviceType::Mouse, *mice);
        }

        SDL_free(mice);
    }
}