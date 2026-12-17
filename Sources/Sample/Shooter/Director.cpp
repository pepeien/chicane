#include "Sample/Shooter/Director.reflected.hpp"

#include <algorithm>

#include <Chicane/Core/String.hpp>
#include <Chicane/Core/Window.hpp>
#include <Chicane/Kerb/Collision/Preset.hpp>
#include <Chicane/Kerb/Engine.hpp>
#include <Chicane/Kerb/Gravity.hpp>
#include <Chicane/Kerb/Object/Layer.hpp>
#include <Chicane/Runtime/Controller.hpp>
#include <Chicane/Runtime/Instance.hpp>
#include <Chicane/Runtime/Scene.hpp>
#include <Chicane/Runtime/Scene/Actor/Pawn.hpp>
#include <Chicane/Runtime/Scene/Component/Camera.hpp>
#include <Chicane/Runtime/Scene/Object/Origin.hpp>

#include "Sample/Shooter/Actor/Apple.hpp"
#include "Sample/Shooter/Actor/Character.hpp"

static constexpr inline const std::uint32_t APPLE_DEPTH_COUNT   = 2;
static constexpr inline const std::uint32_t APPLE_COLUMN_COUNT  = 5;
static constexpr inline const std::uint32_t APPLE_ROW_COUNT     = 2;
static constexpr inline const float         APPLE_STEP          = 20.0f;
static constexpr inline const float         WORLD_GRAVITY_SCALE = 10.0f;

ShooterDirector::ShooterDirector()
    : Chicane::Director(),
      m_score(0),
      m_maxScore(0),
      m_scoreObservable(),
      m_restartToken(0)
{}

ShooterDirector::~ShooterDirector()
{
    if (m_restartToken == 0)
    {
        return;
    }

    if (Chicane::Scene* scene = getScene())
    {
        scene->unsubscribe(m_restartToken);
    }
}

void ShooterDirector::play()
{
    Chicane::Scene* scene = getScene();
    if (!scene)
    {
        return;
    }

    if (!scene->ownsObjects())
    {
        scene->runOnOwner([this]() { play(); });

        return;
    }

    if (isPlaying())
    {
        return;
    }

    if (!isPaused())
    {
        beginMatch();
    }

    commitPlay();
}

void ShooterDirector::stop()
{
    Chicane::Scene* scene = getScene();
    if (!scene)
    {
        return;
    }

    if (!scene->ownsObjects())
    {
        scene->runOnOwner([this]() { stop(); });

        return;
    }

    blurWindow();
    releasePlayer();
    commitStop();
}

Chicane::String ShooterDirector::sessionView() const
{
    return "Assets/Sample/Shooter/UI/Views/Home/Index.grid";
}

void ShooterDirector::onSessionPresented()
{
    publishScore();
}

std::uint32_t ShooterDirector::getScore() const
{
    return m_score;
}

void ShooterDirector::incrementScore(std::uint32_t inScore)
{
    m_score = std::min(m_score + inScore, m_maxScore);

    m_scoreObservable.next(m_score);

    publishScore();
}

Chicane::EventSubscription<std::uint32_t> ShooterDirector::watchScore(std::function<void(std::uint32_t)> inNext)
{
    return m_scoreObservable.subscribe(inNext).next(m_score);
}

std::uint32_t ShooterDirector::getMaxScore() const
{
    return m_maxScore;
}

bool ShooterDirector::didReachMaxScore() const
{
    return m_maxScore > 0 && m_score >= m_maxScore;
}

void ShooterDirector::publishScore()
{
    Chicane::Scene* scene = getScene();
    if (!scene)
    {
        return;
    }

    scene->send("score", Chicane::String::sSprint("%u / %u", m_score, m_maxScore));

    if (!didReachMaxScore())
    {
        return;
    }

    scene->send("victory", "");

    blurWindow();
}

void ShooterDirector::onAttached()
{
    configureWorld();

    Chicane::Scene* scene = getScene();
    if (!scene)
    {
        return;
    }

    m_restartToken = scene->subscribe(
        "restart",
        [this](const Chicane::String&)
        {
            stop();
            play();
        }
    );
}

void ShooterDirector::beginMatch()
{
    m_score = 0;

    spawnApples();
    publishScore();
    possessPlayer();
    focusWindow();
}

void ShooterDirector::spawnApples()
{
    Chicane::Scene* scene = getScene();
    if (!scene)
    {
        return;
    }

    const Chicane::Vec3 startPosition(
        -(APPLE_COLUMN_COUNT * APPLE_STEP) * 0.5f,
        (APPLE_DEPTH_COUNT * APPLE_STEP) * 0.5f,
        (APPLE_ROW_COUNT * APPLE_STEP) * 0.5f
    );
    Chicane::Vec3 position = startPosition;

    m_maxScore = APPLE_ROW_COUNT * APPLE_COLUMN_COUNT * APPLE_DEPTH_COUNT;

    for (std::uint32_t depth = 0; depth < APPLE_DEPTH_COUNT; depth++)
    {
        for (std::uint32_t row = 0; row < APPLE_ROW_COUNT; row++)
        {
            for (std::uint32_t column = 0; column < APPLE_COLUMN_COUNT; column++)
            {
                Apple* apple = scene->createActor<Apple>();
                apple->setOrigin(Chicane::ObjectOrigin::Spawned);
                apple->setInitialPosition(position);

                position.x += APPLE_STEP;
            }

            position.x = startPosition.x;
            position.z += APPLE_STEP;
        }

        position.y += APPLE_STEP;
        position.z = startPosition.z;
    }
}

void ShooterDirector::possessPlayer()
{
    Chicane::Scene* scene = getScene();
    if (!scene)
    {
        return;
    }

    Chicane::Instance* instance = scene->getInstance();
    if (!instance)
    {
        return;
    }

    Chicane::Controller* controller = instance->getController();
    if (!controller)
    {
        return;
    }

    Character* player = nullptr;
    for (Character* character : scene->getActors<Character>())
    {
        if (!character)
        {
            continue;
        }

        player = character;

        break;
    }

    if (!player)
    {
        return;
    }

    if (controller->isAttached())
    {
        controller->deattach();
    }

    if (player->isControlled())
    {
        return;
    }

    for (Chicane::CCamera* camera : scene->getComponents<Chicane::CCamera>())
    {
        if (!camera)
        {
            continue;
        }

        camera->deactivate();
    }

    controller->attachTo(player);

    for (Chicane::Object* attachment : player->getAttachments())
    {
        Chicane::CCamera* camera = dynamic_cast<Chicane::CCamera*>(attachment);
        if (!camera)
        {
            continue;
        }

        camera->activate();
    }
}

void ShooterDirector::releasePlayer()
{
    Chicane::Scene* scene = getScene();
    if (!scene)
    {
        return;
    }

    Chicane::Instance* instance = scene->getInstance();
    if (!instance)
    {
        return;
    }

    Chicane::Controller* controller = instance->getController();
    if (!controller || !controller->isAttached())
    {
        return;
    }

    if (dynamic_cast<const Character*>(controller->getPawn()))
    {
        controller->deattach();
    }
}

void ShooterDirector::focusWindow()
{
    Chicane::Scene* scene = getScene();
    if (!scene)
    {
        return;
    }

    Chicane::Instance* instance = scene->getInstance();
    if (!instance)
    {
        return;
    }

    if (Chicane::Window* window = instance->getWindow())
    {
        window->focus();
    }
}

void ShooterDirector::blurWindow()
{
    Chicane::Scene* scene = getScene();
    if (!scene)
    {
        return;
    }

    Chicane::Instance* instance = scene->getInstance();
    if (!instance)
    {
        return;
    }

    if (Chicane::Window* window = instance->getWindow())
    {
        window->blur();
    }
}

void ShooterDirector::configureWorld()
{
    Chicane::Scene* scene = getScene();
    if (!scene)
    {
        return;
    }

    Chicane::Instance* instance = scene->getInstance();
    if (!instance || !instance->hasKerb())
    {
        return;
    }

    Chicane::Kerb::Engine& kerb = instance->getKerb();
    kerb.defineCollisionPreset(
        Chicane::Kerb::CollisionPreset::Custom_0,
        false,
        {Chicane::Kerb::ObjectLayer::NonMoving, Chicane::Kerb::ObjectLayer::Custom_0}
    );
    kerb.setGravity(Chicane::Kerb::Gravity::sDown(Chicane::Kerb::Gravity::Earth * WORLD_GRAVITY_SCALE));
}
