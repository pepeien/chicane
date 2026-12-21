#include "Editor/Tool.hpp"

#include <cstdlib>

#include <Chicane/Core/List/Push.hpp>
#include <Chicane/Runtime/Application.hpp>
#include <Chicane/Core/Log.hpp>
#include <Chicane/Grid/Component.hpp>
#include <Chicane/Grid/Component/Viewport.hpp>
#include <Chicane/Renderer.hpp>
#include <Chicane/Runtime/Instance/CreateInfo.hpp>
#include <Chicane/Runtime/Instance/Transport.hpp>
#include <Chicane/Runtime/Scene/Actor.hpp>
#include <Chicane/Runtime/Scene/Actor/Pawn.hpp>
#include <Chicane/Runtime/Scene/Component/Camera.hpp>
#include <Chicane/Runtime/Scene/Director.hpp>

#include "Editor/Actor/Character.hpp"
#include "Editor/Layer/Grid.hpp"
#include "Editor/Layer/Icon.hpp"
#include "Editor/Layer/Line.hpp"
#include "Editor/Scene.hpp"
#include "Editor/UI/View/Home.hpp"

namespace Editor
{
    Tool& Tool::sInstance()
    {
        Chicane::Tool* tool   = Chicane::Application::sInstance().getHost().getTool(ID);
        Tool*          editor = dynamic_cast<Tool*>(tool);
        if (!editor)
        {
            Chicane::Log::error("Editor is not running");
            std::abort();
        }

        return *editor;
    }

    void Tool::onAttach(Chicane::Instance& inInstance)
    {
        if (!isGuest())
        {
            bind(inInstance);

            return;
        }

        Chicane::InstanceCreateInfo info;

        // Instance
        info.id              = "Editor";
    
        // Window
        info.window.title    = "Chicane Editor";
        info.window.type     = Chicane::WindowType::WindowedBorderless;
        info.window.size     = {1480, 860};
        info.window.position = {72, 72};

        if (Chicane::Window* window = inInstance.getWindow())
        {
            info.window.backend = window->getBackend();
        }

        // Setup
        info.onSetup = [this]()
        {
            if (Chicane::Instance* starting = Chicane::Instance::sStarting())
            {
                bind(*starting);
            }
        };

        open(info);
    }

    void Tool::onDetach(Chicane::Instance& inInstance)
    {
        m_sceneSubscription.complete();
        shutdownLayers();

        if (m_homeScene)
        {
            if (Chicane::Director* director = m_homeScene->getDirector())
            {
                director->deleteController(ID);
            }
        }

        m_homeScene.reset();
        m_viewerScene.reset();
    }

    void Tool::bind(Chicane::Instance& inInstance)
    {
        Chicane::Tool::bind(inInstance);

        if (Chicane::Window* window = inInstance.getWindow())
        {
            window->setType(Chicane::WindowType::WindowedBorderless);
            window->setFocusesOnClick(false);
            window->raise();
            window->centralize();
        }

        inInstance.setView<HomeView>();

        m_sceneSubscription =
            inInstance.watchScene([this](const std::shared_ptr<Chicane::Scene>& inScene) { adoptHome(inScene); });

        inInstance.setScene<Editor::Scene>();

        ensureViewer();
        initLayers();
    }

    std::shared_ptr<Chicane::Scene> Tool::getHomeScene() const
    {
        return m_homeScene;
    }

    std::shared_ptr<ViewerScene> Tool::getViewerScene() const
    {
        return m_viewerScene;
    }

    std::shared_ptr<Chicane::Scene> Tool::getActiveWorld() const
    {
        if (std::shared_ptr<HomeView> home = std::dynamic_pointer_cast<HomeView>(getView()))
        {
            if (home->bIsAssetsWorkspace)
            {
                return m_viewerScene;
            }
        }

        return m_homeScene;
    }

    Chicane::Controller* Tool::getController() const
    {
        if (!m_homeScene)
        {
            return nullptr;
        }

        Chicane::Director* director = m_homeScene->getDirector();
        if (!director)
        {
            return nullptr;
        }

        return director->getController(ID);
    }

    Chicane::Window* Tool::getWindow() const
    {
        return hasInstance() ? getInstance().getWindow() : nullptr;
    }

    std::shared_ptr<Chicane::Grid::View> Tool::getView() const
    {
        return hasInstance() ? getInstance().getView() : nullptr;
    }

    Chicane::Bounds2D Tool::getViewportRect() const
    {
        if (std::shared_ptr<Chicane::Grid::View> view = getView())
        {
            Chicane::Grid::Component* hovered = view->getHovered();
            for (Chicane::Grid::Component* node = hovered; node != nullptr; node = node->getParent())
            {
                if (node->getTag().equals(Chicane::Grid::Viewport::TAG_ID) &&
                    !node->getAttribute(Chicane::Grid::Component::ON_HOVER_ATTRIBUTE_NAME).isEmpty())
                {
                    return node->getDrawBounds();
                }

                if (node->isRoot())
                {
                    break;
                }
            }
        }

        return hasInstance() ? getInstance().getScreenViewportRect() : Chicane::Bounds2D();
    }

    Chicane::CView* Tool::getViewportView() const
    {
        return hasInstance() ? getInstance().getViewTargetView("View") : nullptr;
    }

    void Tool::activateHomeScene()
    {
        Chicane::Instance&   instance   = getInstance();
        Chicane::Controller* controller = getController();

        if (controller)
        {
            const Chicane::APawn* pawn = controller->getPawn<Chicane::APawn>();
            if (pawn && m_viewerScene && pawn->getScene() == m_viewerScene.get())
            {
                controller->popPawn();
            }
        }

        if (m_viewerScene && instance.getScene() == m_viewerScene)
        {
            instance.popScene();
        }

        bindViewTarget(m_homeScene, m_homeScene.get());
    }

    void Tool::activateViewerScene()
    {
        ensureViewer();

        Chicane::Instance& instance = getInstance();
        instance.pushScene(m_viewerScene);

        if (Chicane::Controller* controller = getController())
        {
            Character* character = findEditorPawn(m_viewerScene);
            if (character && controller->getPawn<Chicane::APawn>() != character)
            {
                controller->pushPawn(character);
                activatePawnCameras(m_viewerScene, character);
            }
        }

        bindViewTarget(m_viewerScene, m_viewerScene.get());
    }

    void Tool::bindViewTarget(const std::shared_ptr<Chicane::Scene>& inScene, Chicane::Scene* inWorld)
    {
        Chicane::Instance& instance = getInstance();
        Chicane::Scene*    world    = inWorld ? inWorld : (inScene ? inScene.get() : nullptr);

        if (!inScene)
        {
            instance.setViewTarget("View", nullptr);

            return;
        }

        if (Character* character = findEditorPawn(inScene))
        {
            for (Chicane::Object* attachment : character->getAttachments())
            {
                Chicane::CCamera* camera = dynamic_cast<Chicane::CCamera*>(attachment);
                if (!camera)
                {
                    continue;
                }

                instance.setViewTarget("View", camera, world);

                return;
            }
        }

        for (Chicane::CCamera* camera : inScene->getComponents<Chicane::CCamera>())
        {
            if (!camera || !camera->isActive())
            {
                continue;
            }

            instance.setViewTarget("View", camera, world);

            return;
        }

        instance.setViewTarget("View", nullptr);
    }

    void Tool::possess(const std::shared_ptr<Chicane::Scene>& inScene)
    {
        spawnEditorPawn(inScene);

        Chicane::Controller* controller = getController();
        if (!controller || !inScene)
        {
            return;
        }

        Character* character = findEditorPawn(inScene);
        if (!character)
        {
            return;
        }

        controller->attachTo(character);
        activatePawnCameras(inScene, character);
        bindViewTarget(inScene, inScene.get());
    }

    void Tool::adoptHome(const std::shared_ptr<Chicane::Scene>& inScene)
    {
        if (!inScene || inScene == m_viewerScene || inScene == m_homeScene)
        {
            return;
        }

        m_homeScene = inScene;

        if (Chicane::Director* director = inScene->getDirector())
        {
            if (Chicane::Controller* controller = director->createController(ID))
            {
                if (Chicane::Instance* instance = inScene->getInstance())
                {
                    controller->bindWindow(instance->getWindow());
                }
            }
        }

        possess(inScene);
        getInstance().transport(Chicane::TransportState::Stop, Chicane::TransportSystem::Physics);
    }

    void Tool::ensureViewer()
    {
        if (m_viewerScene)
        {
            return;
        }

        m_viewerScene = std::make_shared<ViewerScene>();
        m_viewerScene->setInstance(&getInstance());
        m_viewerScene->load();
    }

    void Tool::initLayers()
    {
        if (m_bLayersAdded)
        {
            return;
        }

        Chicane::Renderer::Instance* renderer = getInstance().getRenderer();
        if (!renderer)
        {
            return;
        }

        Chicane::ListPush<Chicane::Renderer::Layer*> grid;
        grid.strategy  = Chicane::ListPushStrategy::After;
        grid.predicate = [](Chicane::Renderer::Layer* inLayer)
        { return inLayer->getId().equals(Chicane::Renderer::SCENE_MESH_LAYER_ID); };
        renderer->addBackendLayer<LGrid>(grid);

        Chicane::ListPush<Chicane::Renderer::Layer*> line;
        line.strategy  = Chicane::ListPushStrategy::After;
        line.predicate = [](Chicane::Renderer::Layer* inLayer)
        { return inLayer->getId().equals(Chicane::Renderer::SCENE_LINE_LAYER_ID); };
        renderer->addBackendLayer<LLine>(line);

        Chicane::ListPush<Chicane::Renderer::Layer*> icon;
        icon.strategy  = Chicane::ListPushStrategy::After;
        icon.predicate = [](Chicane::Renderer::Layer* inLayer) { return inLayer->getId().equals(LLine::LAYER_ID); };
        renderer->addBackendLayer<LIcon>(icon);

        m_bLayersAdded = true;
    }

    void Tool::shutdownLayers()
    {
        if (!m_bLayersAdded || !hasInstance())
        {
            return;
        }

        Chicane::Renderer::Instance* renderer = getInstance().getRenderer();
        if (!renderer)
        {
            m_bLayersAdded = false;

            return;
        }

        renderer->removeBackendLayer("Editor_Scene_Grid");
        renderer->removeBackendLayer("Editor_Scene_Icon");
        renderer->removeBackendLayer(LLine::LAYER_ID);

        m_bLayersAdded = false;
    }

    void Tool::spawnEditorPawn(const std::shared_ptr<Chicane::Scene>& inScene)
    {
        if (!inScene || findEditorPawn(inScene))
        {
            return;
        }

        Character* character = inScene->createActor<Character>();
        if (character)
        {
            character->setIsTransient(true);
        }
    }

    Character* Tool::findEditorPawn(const std::shared_ptr<Chicane::Scene>& inScene) const
    {
        if (!inScene)
        {
            return nullptr;
        }

        for (Chicane::Actor* actor : inScene->getActors())
        {
            Character* character = dynamic_cast<Character*>(actor);
            if (character)
            {
                return character;
            }
        }

        return nullptr;
    }

    void Tool::activatePawnCameras(const std::shared_ptr<Chicane::Scene>& inScene, Character* inCharacter)
    {
        if (!inScene || !inCharacter)
        {
            return;
        }

        for (Chicane::CCamera* camera : inScene->getComponents<Chicane::CCamera>())
        {
            if (!camera)
            {
                continue;
            }

            camera->deactivate();
        }

        for (Chicane::Object* attachment : inCharacter->getAttachments())
        {
            Chicane::CCamera* camera = dynamic_cast<Chicane::CCamera*>(attachment);
            if (!camera)
            {
                continue;
            }

            camera->activate();
        }
    }
}
