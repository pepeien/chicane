#include "Sample/Shooter/Scene.hpp"

#include <Chicane/Kerb/Collision/Preset.hpp>
#include <Chicane/Kerb/Engine.hpp>
#include <Chicane/Kerb/Gravity.hpp>
#include <Chicane/Kerb/Object/Layer.hpp>
#include <Chicane/Runtime/Instance.hpp>
#include <Chicane/Runtime/Scene/Actor/Camera.hpp>

#include "Actor/Apple.hpp"

#include "Game.hpp"

static constexpr inline const std::uint32_t APPLE_DEPTH_COUNT   = 2;
static constexpr inline const std::uint32_t APPLE_COLUMN_COUNT  = 5;
static constexpr inline const std::uint32_t APPLE_ROW_COUNT     = 2;
static constexpr inline const float         APPLE_STEP          = 20.0f;
static constexpr inline const float         WORLD_GRAVITY_SCALE = 10.0f;

Scene::Scene()
    : Chicane::Scene()
{}

void Scene::onLoad()
{
    if (Chicane::Instance* instance = getInstance())
    {
        Chicane::Kerb::Engine& kerb = instance->getKerb();
        kerb.defineCollisionPreset(
            Chicane::Kerb::CollisionPreset::Custom_0,
            false,
            {Chicane::Kerb::ObjectLayer::NonMoving, Chicane::Kerb::ObjectLayer::Custom_0}
        );
        kerb.setGravity(Chicane::Kerb::Gravity::sDown(Chicane::Kerb::Gravity::Earth * WORLD_GRAVITY_SCALE));
    }

    subscribe("restart", [this](const Chicane::String&) { restart(); });

    open(DEFAULT_SCRIPT);

    spawnApples();
}

void Scene::restart()
{
    Game::reset();

    open(DEFAULT_SCRIPT);

    spawnApples();
}

void Scene::activateLeftCamera()
{
    if (Chicane::ACamera* targetCamera = getActor<Chicane::ACamera>(LEFT_CAMERA_ID))
    {
        targetCamera->component->activate();

        if (Chicane::ACamera* camera = getActor<Chicane::ACamera>(RIGHT_CAMERA_ID))
        {
            camera->component->deactivate();
        }

        if (Chicane::ACamera* camera = getActor<Chicane::ACamera>(CENTER_CAMERA_ID))
        {
            camera->component->deactivate();
        }
    }
}

void Scene::activateCenterCamera()
{
    if (Chicane::ACamera* targetCamera = getActor<Chicane::ACamera>(CENTER_CAMERA_ID))
    {
        targetCamera->component->activate();

        if (Chicane::ACamera* camera = getActor<Chicane::ACamera>(LEFT_CAMERA_ID))
        {
            camera->component->deactivate();
        }

        if (Chicane::ACamera* camera = getActor<Chicane::ACamera>(RIGHT_CAMERA_ID))
        {
            camera->component->deactivate();
        }
    }
}

void Scene::activateRightCamera()
{
    if (Chicane::ACamera* targetCamera = getActor<Chicane::ACamera>(RIGHT_CAMERA_ID))
    {
        targetCamera->component->activate();

        if (Chicane::ACamera* camera = getActor<Chicane::ACamera>(LEFT_CAMERA_ID))
        {
            camera->component->deactivate();
        }

        if (Chicane::ACamera* camera = getActor<Chicane::ACamera>(CENTER_CAMERA_ID))
        {
            camera->component->deactivate();
        }
    }
}

void Scene::disableCameras()
{
    if (Chicane::ACamera* camera = getActor<Chicane::ACamera>(LEFT_CAMERA_ID))
    {
        camera->component->deactivate();
    }

    if (Chicane::ACamera* camera = getActor<Chicane::ACamera>(CENTER_CAMERA_ID))
    {
        camera->component->deactivate();
    }

    if (Chicane::ACamera* camera = getActor<Chicane::ACamera>(RIGHT_CAMERA_ID))
    {
        camera->component->deactivate();
    }
}

void Scene::spawnApples()
{
    const Chicane::Vec3 startPosition(
        -(APPLE_COLUMN_COUNT * APPLE_STEP) * 0.5f,
        (APPLE_DEPTH_COUNT * APPLE_STEP) * 0.5f,
        (APPLE_ROW_COUNT * APPLE_STEP) * 0.5f
    );
    Chicane::Vec3 position = startPosition;

    Game::setMaxScore(APPLE_ROW_COUNT * APPLE_COLUMN_COUNT * APPLE_DEPTH_COUNT);

    for (std::uint32_t depth = 0; depth < APPLE_DEPTH_COUNT; depth++)
    {
        for (std::uint32_t row = 0; row < APPLE_ROW_COUNT; row++)
        {
            for (std::uint32_t column = 0; column < APPLE_COLUMN_COUNT; column++)
            {
                Apple* apple = createActor<Apple>();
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
