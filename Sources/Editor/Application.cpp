#include "Editor/Application.hpp"

#include <cstdlib>

#include <Chicane/Core/List/Push.hpp>
#include <Chicane/Core/Log.hpp>
#include <Chicane/Core/Window/Backend.hpp>
#include <Chicane/Core/Window/Type.hpp>

#include <Chicane/Grid/Component.hpp>
#include <Chicane/Grid/Component/Viewport.hpp>
#include <Chicane/Renderer.hpp>

#include <Chicane/Runtime/Instance.hpp>
#include <Chicane/Runtime/Scene/Component/Camera.hpp>

#include "Editor/Actor/Character.hpp"
#include "Editor/Layer/Grid.hpp"
#include "Editor/Layer/Icon.hpp"
#include "Editor/Layer/Line.hpp"
#include "Editor/UI/View/Home.hpp"

namespace Editor
{
    Application* Application::s_instance = nullptr;

    static Chicane::WindowSettings overlayWindowSettings(const Chicane::WindowSettings& inOverlay)
    {
        Chicane::WindowSettings defaults;
        defaults.title   = "Chicane Editor";
        defaults.icon    = "Assets/Editor/Icon.png";
        defaults.display = 0;
        defaults.type    = Chicane::WindowType::WindowedBorderless;
        defaults.backend = Chicane::WindowBackend::Vulkan;

        const Chicane::WindowSettings empty{};

        Chicane::WindowSettings result = defaults;
        if (!inOverlay.title.equals(empty.title))
        {
            result.title = inOverlay.title;
        }
        if (inOverlay.icon != empty.icon)
        {
            result.icon = inOverlay.icon;
        }
        if (inOverlay.size.x != empty.size.x || inOverlay.size.y != empty.size.y)
        {
            result.size = inOverlay.size;
        }
        if (inOverlay.position.x != empty.position.x || inOverlay.position.y != empty.position.y)
        {
            result.position = inOverlay.position;
        }
        if (inOverlay.display != empty.display)
        {
            result.display = inOverlay.display;
        }
        if (inOverlay.type != empty.type)
        {
            result.type = inOverlay.type;
        }
        if (inOverlay.backend != empty.backend)
        {
            result.backend = inOverlay.backend;
        }
        if (inOverlay.bIsHidden != empty.bIsHidden)
        {
            result.bIsHidden = inOverlay.bIsHidden;
        }

        return result;
    }

    Application& Application::sInstance()
    {
        if (!s_instance)
        {
            Chicane::Log::error("Editor is not running");
            std::abort();
        }

        return *s_instance;
    }

    void attach(const Chicane::InstanceCreateInfo& inCreateInfo)
    {
        if (Application::s_instance)
        {
            return;
        }

        Chicane::Application* previous = Chicane::Application::sBound();

        Application::s_instance = new Application();
        Application::s_instance->attachInternal(inCreateInfo);
        Chicane::Application::sBind(previous);
    }

    void detach()
    {
        if (!Application::s_instance)
        {
            return;
        }

        Application* application = Application::s_instance;
        application->detachInternal();
        Application::s_instance = nullptr;
        delete application;
    }

    Application::Application()
        : Chicane::Application(),
          m_controller(nullptr),
          m_homeScene(nullptr),
          m_viewerScene(nullptr),
          m_bLayersAdded(false)
    {}

    std::shared_ptr<Chicane::Scene> Application::getHomeScene() const
    {
        return m_homeScene;
    }

    std::shared_ptr<ViewerScene> Application::getViewerScene() const
    {
        return m_viewerScene;
    }

    std::shared_ptr<Chicane::Scene> Application::getActiveWorld() const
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

    Chicane::Window* Application::getWindow() const
    {
        return getInstance().getWindow();
    }

    std::shared_ptr<Chicane::Grid::View> Application::getView() const
    {
        return getInstance().getView();
    }

    Chicane::Bounds2D Application::getViewportRect() const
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

        return getInstance().getScreenViewportRect();
    }

    Chicane::CView* Application::getViewportView() const
    {
        return getInstance().getViewTargetView("View");
    }

    void Application::activateHomeScene()
    {
        getInstance().setScene(m_homeScene);
        possess(m_homeScene);
        bindViewTarget(m_homeScene, m_homeScene.get());
    }

    void Application::activateViewerScene()
    {
        getInstance().setScene(m_viewerScene);
        possess(m_viewerScene);
        bindViewTarget(m_viewerScene, m_viewerScene.get());
    }

    void Application::spawnEditorPawn(const std::shared_ptr<Chicane::Scene>& inScene)
    {
        if (!inScene)
        {
            return;
        }

        for (Character* character : inScene->getActors<Character>())
        {
            if (character)
            {
                return;
            }
        }

        Character* character = inScene->createActor<Character>();
        if (character)
        {
            character->setIsTransient(true);
        }
    }

    void Application::bindViewTarget(const std::shared_ptr<Chicane::Scene>& inScene, Chicane::Scene* inWorld)
    {
        Chicane::Instance& instance = getInstance();
        Chicane::Scene*    world    = inWorld ? inWorld : (inScene ? inScene.get() : nullptr);

        if (!inScene)
        {
            instance.setViewTarget("View", nullptr);

            return;
        }

        for (Character* character : inScene->getActors<Character>())
        {
            if (!character)
            {
                continue;
            }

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

    void Application::initController()
    {
        m_controller = std::make_unique<Chicane::Controller>();
        m_controller->bindWindow(getInstance().getWindow());
        getInstance().setController(m_controller.get());
    }

    void Application::initScene()
    {
        m_homeScene = std::make_shared<Scene>();
        m_homeScene->setInstance(&getInstance());
        m_homeScene->load();
        getInstance().setScene(m_homeScene);

        m_viewerScene = std::make_shared<ViewerScene>();
        m_viewerScene->setInstance(&getInstance());
        m_viewerScene->load();

        spawnEditorPawn(m_homeScene);
        activateHomeScene();

        getInstance().transport(Chicane::TransportState::Stop, Chicane::TransportSystem::Physics);
    }

    void Application::initView()
    {
        getInstance().setView<HomeView>();
    }

    void Application::initLayers()
    {
        Chicane::Window* window = getWindow();
        if (!window)
        {
            return;
        }

        window->watchBackend(
            [this](Chicane::WindowBackend)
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
                icon.predicate = [](Chicane::Renderer::Layer* inLayer)
                { return inLayer->getId().equals(LLine::LAYER_ID); };
                renderer->addBackendLayer<LIcon>(icon);

                m_bLayersAdded = true;
            }
        );
    }

    void Application::shutdownLayers()
    {
        if (!m_bLayersAdded)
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

    void Application::possess(const std::shared_ptr<Chicane::Scene>& inScene)
    {
        Chicane::Controller* controller = m_controller.get();
        if (!controller)
        {
            return;
        }

        if (controller->isAttached())
        {
            controller->deattach();
        }

        if (!inScene)
        {
            return;
        }

        for (Character* character : inScene->getActors<Character>())
        {
            if (!character)
            {
                continue;
            }

            controller->attachTo(character);

            for (Chicane::CCamera* camera : inScene->getComponents<Chicane::CCamera>())
            {
                if (!camera)
                {
                    continue;
                }

                camera->deactivate();
            }

            for (Chicane::Object* attachment : character->getAttachments())
            {
                Chicane::CCamera* camera = dynamic_cast<Chicane::CCamera*>(attachment);
                if (!camera)
                {
                    continue;
                }

                camera->activate();
            }

            return;
        }
    }

    void Application::attachInternal(const Chicane::InstanceCreateInfo& inCreateInfo)
    {
        Chicane::InstanceCreateInfo resolved;
        resolved.window   = overlayWindowSettings(inCreateInfo.window);
        resolved.renderer = inCreateInfo.renderer;
        resolved.modules  = inCreateInfo.modules;
        resolved.onSetup  = [this, onSetup = inCreateInfo.onSetup]()
        {
            initController();
            initScene();
            initView();
            initLayers();

            if (onSetup)
            {
                onSetup();
            }
        };

        getInstance().setCloseCallback(&detach);
        getInstance().start(resolved);
    }

    void Application::detachInternal()
    {
        shutdownLayers();

        if (m_controller && m_controller->isAttached())
        {
            m_controller->deattach();
        }

        getInstance().setViewTarget("View", nullptr);
        getInstance().setController(nullptr);

        m_controller.reset();
        getInstance().stop();

        m_homeScene.reset();
        m_viewerScene.reset();
    }
}
