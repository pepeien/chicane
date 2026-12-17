#include "Sample/Shooter/Actor/Character.reflected.hpp"

#include <cmath>

#include <Chicane/Runtime/Instance.hpp>
#include <Chicane/Runtime/Scene.hpp>
#include <Chicane/Runtime/Scene/Object/Origin.hpp>

#include "Sample/Shooter/Actor/Apple.hpp"
#include "Sample/Shooter/Component/Wand.hpp"
#include "Sample/Shooter/Director.hpp"
#include "Sample/Shooter/Scene.hpp"

constexpr inline float MOVE_COEFFICIENT = 3.0f;
constexpr inline float JUMP_SPEED       = 45.0f;
constexpr inline float GAMEPAD_DEADZONE = 0.3f;
constexpr inline float LOOK_MOUSE_SCALE = 0.5f;

static ShooterDirector* matchDirector(const Chicane::Object& inObject)
{
    Chicane::Scene* scene = inObject.getScene();
    if (!scene)
    {
        return nullptr;
    }

    return scene->getDirector<ShooterDirector>();
}

static Chicane::Window* sceneWindow(const Chicane::Object& inObject)
{
    Chicane::Scene* scene = inObject.getScene();
    if (!scene)
    {
        return nullptr;
    }

    Chicane::Instance* instance = scene->getInstance();
    if (!instance)
    {
        return nullptr;
    }

    return instance->getWindow();
}

Character::Character()
    : Chicane::ACharacter(),
      m_bIsMovingForward(false),
      m_bIsMovingBackward(false),
      m_bIsMovingLeft(false),
      m_bIsMovingRight(false),
      m_padForward(0.0f),
      m_padRight(0.0f),
      m_camera(nullptr),
      m_victorySound(nullptr),
      m_hitSound(nullptr),
      m_scoreWatch()
{}

Character::~Character()
{
    if (m_controller && m_controller->getPawn<Chicane::APawn>() == this)
    {
        m_controller->deattach();
    }

    m_scoreWatch.complete();
}

void Character::onLoad()
{
    Chicane::ACharacter::onLoad();

    setMoveScale(MOVE_COEFFICIENT);
    enablePhysics();

    m_victorySound = getScene()->getComponent<Chicane::CSound>(VICTORY_SOUND_ID);

    m_hitSound = getScene()->createComponent<Chicane::CSound>();
    if (m_hitSound)
    {
        m_hitSound->setOrigin(Chicane::ObjectOrigin::Native);
        m_hitSound->setId(HIT_SOUND_ID);
        m_hitSound->attachTo(this);
        m_hitSound->load("Assets/Sample/Shooter/Sounds/Hit.bsnd");
        m_hitSound->activate();
    }

    if (ShooterDirector* director = matchDirector(*this))
    {
        m_scoreWatch = director->watchScore(
            [this](std::uint32_t)
            {
                if (!m_victorySound && getScene())
                {
                    m_victorySound = getScene()->getComponent<Chicane::CSound>(VICTORY_SOUND_ID);
                }

                ShooterDirector* match = matchDirector(*this);
                if (m_victorySound && match && match->didReachMaxScore())
                {
                    m_victorySound->play();
                }
            });
    }
}

void Character::onInput()
{
    refreshMoveInput();

    Chicane::ACharacter::onInput();
}

void Character::onControlAttachment()
{
    m_controller->bindEvent(std::bind(&Character::onMouseMotion, this, std::placeholders::_1));

    m_controller->bindEvent(Chicane::Input::MouseButton::Left,
                            Chicane::Input::Status::Pressed,
                            std::bind(&Character::onLeftClick, this));

    const auto bindMoveKey = [this](Chicane::Input::KeyboardButton inButton)
    {
        m_controller->bindEvent(inButton,
                                Chicane::Input::Status::Pressed,
                                [this, inButton]() { onMoveKey(inButton, true); });
        m_controller->bindEvent(inButton,
                                Chicane::Input::Status::Released,
                                [this, inButton]() { onMoveKey(inButton, false); });
    };

    bindMoveKey(Chicane::Input::KeyboardButton::W);
    bindMoveKey(Chicane::Input::KeyboardButton::S);
    bindMoveKey(Chicane::Input::KeyboardButton::A);
    bindMoveKey(Chicane::Input::KeyboardButton::D);
    m_controller->bindEvent(Chicane::Input::KeyboardButton::Space,
                            Chicane::Input::Status::Pressed,
                            std::bind(&Character::onJump, this));
    m_controller->bindEvent(Chicane::Input::KeyboardButton::Escape,
                            Chicane::Input::Status::Released,
                            std::bind(&Character::onRightClick, this));

    m_controller->bindEvent(Chicane::Input::KeyboardButton::F1,
                            Chicane::Input::Status::Released,
                            [this]()
                            {
                                if (Chicane::CCamera* view = camera())
                                {
                                    view->activate();
                                }

                                if (Scene* game = dynamic_cast<Scene*>(getScene()))
                                {
                                    game->disableCameras();
                                }
                            });
    m_controller->bindEvent(Chicane::Input::KeyboardButton::F2,
                            Chicane::Input::Status::Released,
                            [this]()
                            {
                                if (Scene* game = dynamic_cast<Scene*>(getScene()))
                                {
                                    game->activateLeftCamera();
                                }

                                if (Chicane::CCamera* view = camera())
                                {
                                    view->deactivate();
                                }
                            });
    m_controller->bindEvent(Chicane::Input::KeyboardButton::F3,
                            Chicane::Input::Status::Released,
                            [this]()
                            {
                                if (Scene* game = dynamic_cast<Scene*>(getScene()))
                                {
                                    game->activateCenterCamera();
                                }

                                if (Chicane::CCamera* view = camera())
                                {
                                    view->deactivate();
                                }
                            });
    m_controller->bindEvent(Chicane::Input::KeyboardButton::F4,
                            Chicane::Input::Status::Released,
                            [this]()
                            {
                                if (Scene* game = dynamic_cast<Scene*>(getScene()))
                                {
                                    game->activateRightCamera();
                                }
                            });

    m_controller->bindEvent(std::bind(&Character::onGamepadMotion, this, std::placeholders::_1));

    m_controller->bindEvent(Chicane::Input::GamepadButton::South,
                            Chicane::Input::Status::Pressed,
                            std::bind(&Character::onJump, this));

    m_controller->bindEvent(Chicane::Input::GamepadButton::LeftShoulder,
                            Chicane::Input::Status::Pressed,
                            std::bind(&Character::onShoot, this));

    m_controller->bindEvent(Chicane::Input::GamepadButton::Start,
                            Chicane::Input::Status::Released,
                            std::bind(&Character::onRightClick, this));
}

void Character::onMouseMotion(const Chicane::Input::MouseMotionEvent& inEvent)
{
    onLook(-inEvent.relativeLocation.x * LOOK_MOUSE_SCALE, -inEvent.relativeLocation.y * LOOK_MOUSE_SCALE);
}

void Character::onGamepadMotion(const Chicane::Input::GamepadMotionEvent& inEvent)
{
    switch (inEvent.axis)
    {
    case Chicane::Input::GamepadAxis::LeftX:
    case Chicane::Input::GamepadAxis::LeftY: {
        const float value      = std::abs(inEvent.value) <= GAMEPAD_DEADZONE ? 0.0f : inEvent.value;
        const bool  bAxisLeftY = static_cast<bool>(inEvent.axis == Chicane::Input::GamepadAxis::LeftY);

        if (bAxisLeftY)
        {
            m_padForward = -value;
        }

        if (!bAxisLeftY)
        {
            m_padRight = value;
        }

        refreshMoveInput();

        break;
    }

    case Chicane::Input::GamepadAxis::RightX:
    case Chicane::Input::GamepadAxis::RightY: {
        const bool bAxisRightY = static_cast<bool>(inEvent.axis == Chicane::Input::GamepadAxis::RightY);

        if (bAxisRightY)
        {
            onLook(0.0f, -inEvent.value);
        }

        if (!bAxisRightY)
        {
            onLook(-inEvent.value, 0.0f);
        }

        break;
    }

    case Chicane::Input::GamepadAxis::RightTrigger:
        onShoot();

        break;

    default:
        break;
    }
}

void Character::onLeftClick()
{
    if (ShooterDirector* match = matchDirector(*this))
    {
        if (match->didReachMaxScore())
        {
            return;
        }
    }

    Chicane::Window* window = sceneWindow(*this);
    if (!window || !window->isFocused())
    {
        if (window && window->focusesOnClick())
        {
            window->focus();
        }

        return;
    }

    onShoot();
}

void Character::onRightClick()
{
    if (Chicane::Window* window = sceneWindow(*this))
    {
        window->switchFocus();
    }
}

void Character::onMoveKey(Chicane::Input::KeyboardButton inButton, bool bInIsHeld)
{
    switch (inButton)
    {
    case Chicane::Input::KeyboardButton::W:
        m_bIsMovingForward = bInIsHeld;

        break;

    case Chicane::Input::KeyboardButton::S:
        m_bIsMovingBackward = bInIsHeld;

        break;

    case Chicane::Input::KeyboardButton::A:
        m_bIsMovingLeft = bInIsHeld;

        break;

    case Chicane::Input::KeyboardButton::D:
        m_bIsMovingRight = bInIsHeld;

        break;

    default:
        return;
    }

    refreshMoveInput();
}

void Character::refreshMoveInput()
{
    Chicane::Window* window = sceneWindow(*this);
    if (!window || !window->isFocused())
    {
        setMoveInput(0.0f, 0.0f);

        return;
    }

    const float forward = (m_bIsMovingForward ? 1.0f : 0.0f) - (m_bIsMovingBackward ? 1.0f : 0.0f) + m_padForward;
    const float right   = (m_bIsMovingRight ? 1.0f : 0.0f) - (m_bIsMovingLeft ? 1.0f : 0.0f) + m_padRight;

    setMoveInput(forward, right);
}

void Character::onShoot()
{
    Chicane::Window*  window = sceneWindow(*this);
    Chicane::CCamera* view   = camera();
    if (!window || !window->isFocused() || !view)
    {
        return;
    }

    const Chicane::Vec3 aim = view->getForward();

    Chicane::SceneTraceRequest request = Chicane::SceneTraceRequest::sLine();
    request.origin                     = view->getTranslation();
    request.destination                = request.origin + (aim * view->getFarClip());
    request.preset                     = Chicane::Kerb::CollisionPreset::Custom_0;

    Chicane::Vec3 impact = request.destination;

    std::vector<Chicane::SceneTraceResponse> response;
    if (getScene()->traceMulti(response, request, {this}))
    {
        for (const Chicane::SceneTraceResponse& hit : response)
        {
            if (!hit.object || hit.object == this || hit.object->isDescendantOf(this))
            {
                continue;
            }

            Chicane::Object* current = hit.object;
            while (current && !dynamic_cast<Chicane::Actor*>(current))
            {
                current = current->getParent();
            }

            if (!current || current == this || current->isDescendantOf(this))
            {
                continue;
            }

            impact = hit.location;

            if (Apple* apple = dynamic_cast<Apple*>(current))
            {
                if (apple->onHit(this) && m_hitSound)
                {
                    m_hitSound->play();
                }

                getScene()->removeActor(apple);
            }

            break;
        }
    }

    if (Wand* wand = getScene()->getComponent<Wand>(Wand::ID))
    {
        wand->playFire(aim, impact);
    }
}

Chicane::CCamera* Character::camera()
{
    if (!m_camera && getScene())
    {
        m_camera = getScene()->getComponent<Chicane::CCamera>(CAMERA_ID);
    }

    return m_camera;
}

void Character::onLook(float inX, float inY)
{
    Chicane::CCamera* view   = camera();
    Chicane::Window*  window = sceneWindow(*this);
    if (!window || !window->isFocused() || !view)
    {
        return;
    }

    view->addRelativeRotation(inY, 0.0f, 0.0f);

    addYaw(inX);
}

void Character::onJump()
{
    Chicane::Window* window = sceneWindow(*this);
    if (!window || !window->isFocused())
    {
        return;
    }

    jump(JUMP_SPEED);
}
