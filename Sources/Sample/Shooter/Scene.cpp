#include "Sample/Shooter/Scene.hpp"

#include <Chicane/Runtime/Scene/Actor/Camera.hpp>
#include <Chicane/Runtime/Scene/Director.hpp>

Scene::Scene()
    : Chicane::Scene()
{}

void Scene::onLoad()
{
    open(DEFAULT_SCRIPT);

    if (Chicane::Director* director = getDirector())
    {
        director->play();
    }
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
