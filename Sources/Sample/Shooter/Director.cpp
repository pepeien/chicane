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
#include <Chicane/Runtime/Scene/Component/Sound.hpp>
#include <Chicane/Runtime/Scene/Object/Origin.hpp>

#include "Sample/Shooter/Actor/Apple.hpp"
#include "Sample/Shooter/Actor/Character.hpp"
#include "Sample/Shooter/UI/View/Home.hpp"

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

void ShooterDirector::load()
{
    Chicane::Scene* scene = getScene();
    if (!scene)
    {
        return;
    }

    configureWorld();

    if (m_restartToken == 0)
    {
        m_restartToken = scene->subscribe("restart",
                                          [this](const Chicane::String&)
                                          {
                                              stop();
                                              play();
                                          });
    }

    if (Chicane::Instance* instance = scene->getInstance())
    {
        if (!instance->getView())
        {
            instance->setView<HomeView>();
        }
    }

    publishScore();
    Chicane::Director::load();
}

void ShooterDirector::unload()
{
    if (m_restartToken != 0)
    {
        if (Chicane::Scene* scene = getScene())
        {
            scene->unsubscribe(m_restartToken);
        }

        m_restartToken = 0;
    }

    Chicane::Director::unload();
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

void ShooterDirector::onPlayEnded()
{
    blurWindow();
    releasePlayer();
}

std::unique_ptr<Chicane::Grid::View> ShooterDirector::createSessionView(Chicane::Box::Engine* inBox)
{
    return std::make_unique<HomeView>(inBox);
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

void ShooterDirector::beginMatch()
{
    m_score = 0;

    if (Chicane::Scene* scene = getScene())
    {
        if (Chicane::CSound* victory = scene->getComponent<Chicane::CSound>("Victory"))
        {
            victory->stop();
        }
    }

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

    const Chicane::Vec3 startPosition(-(APPLE_COLUMN_COUNT * APPLE_STEP) * 0.5f,
                                      (APPLE_DEPTH_COUNT * APPLE_STEP) * 0.5f,
                                      (APPLE_ROW_COUNT * APPLE_STEP) * 0.5f);
    Chicane::Vec3       position = startPosition;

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

    Chicane::Controller* controller = controllerFor(instance->getWindow());
    if (!controller)
    {
        return;
    }

    Character* player = nullptr;
    for (Chicane::Actor* actor : scene->getActors())
    {
        Character* character = dynamic_cast<Character*>(actor);
        if (!character || character->isTransient())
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

    controller->pushPawn(player);

    for (Chicane::Component* component : scene->getComponents())
    {
        Chicane::CCamera* camera = dynamic_cast<Chicane::CCamera*>(component);
        if (!camera)
        {
            continue;
        }

        camera->deactivate();
    }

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

    Chicane::Controller* controller = controllerFor(instance->getWindow());
    if (!controller || !controller->isAttached())
    {
        return;
    }

    if (dynamic_cast<const Character*>(controller->getPawn()))
    {
        controller->popPawn();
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

    Chicane::Window* window = instance->getWindow();
    if (!window)
    {
        return;
    }

    if (instance == &instance->getHost() && instance->hasTools())
    {
        return;
    }

    window->focus();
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
    kerb.defineCollisionPreset(Chicane::Kerb::CollisionPreset::Custom_0,
                               false,
                               {Chicane::Kerb::ObjectLayer::NonMoving, Chicane::Kerb::ObjectLayer::Custom_0});
    kerb.setGravity(Chicane::Kerb::Gravity::sDown(Chicane::Kerb::Gravity::Earth * WORLD_GRAVITY_SCALE));
}
