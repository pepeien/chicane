#pragma once

#include <array>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <utility>
#include <vector>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Engine.hpp"
#include "Chicane/Drift/Engine.hpp"
#include "Chicane/Kerb/Engine.hpp"
#include "Chicane/Screech/Engine.hpp"
#include "Chicane/Smoke/Engine.hpp"
#include "Chicane/Core/FileSystem/Path.hpp"
#include "Chicane/Core/Script/Event.hpp"
#include "Chicane/Core/Math/Bounds/2D.hpp"
#include "Chicane/Core/Math/Vec/Vec4.hpp"
#include "Chicane/Core/Window.hpp"

#include "Chicane/Grid/View.hpp"

#include "Chicane/Renderer/Draw/Poly/2D/Command.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Command.hpp"
#include "Chicane/Renderer/Instance.hpp"
#include "Chicane/Renderer/View/Target.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Instance/Application.hpp"
#include "Chicane/Runtime/Instance/CreateInfo.hpp"
#include "Chicane/Runtime/Instance/Events.hpp"
#include "Chicane/Runtime/Instance/Flags.hpp"
#include "Chicane/Runtime/Instance/Grid.hpp"
#include "Chicane/Runtime/Instance/Renderer.hpp"
#include "Chicane/Runtime/Instance/Scene.hpp"
#include "Chicane/Runtime/Instance/State.hpp"
#include "Chicane/Runtime/Instance/System.hpp"
#include "Chicane/Runtime/Instance/Systems.hpp"
#include "Chicane/Runtime/Instance/Transport.hpp"
#include "Chicane/Runtime/Instance/ViewTargetBinding.hpp"
#include "Chicane/Runtime/Instance/Window.hpp"
#include "Chicane/Runtime/Instance/Telemetry.hpp"
#include "Chicane/Runtime/Controller.hpp"
#include "Chicane/Runtime/Scene.hpp"
#include "Chicane/Runtime/Scene/Component/View.hpp"
#include "Chicane/Runtime/Scene/Trace/Request.hpp"
#include "Chicane/Runtime/Tool.hpp"

namespace Chicane
{
    class Application;

    class CHICANE_RUNTIME Instance
    {
        friend class Application;

    public:
        static Instance* sStarting();

    private:
        // Lifecycle
        static void sRegister(Instance* inInstance);
        static void sUnregister(Instance* inInstance);
        static void sClose(Instance* inInstance);
        static void sFrameAll();
        static void sStopOthers(Instance* inKeep);

    public:
        explicit Instance(Application& inApplication);
        ~Instance();
        Instance(const Instance&) = delete;
        Instance(Instance&&)      = delete;

    public:
        Instance& operator=(const Instance&) = delete;
        Instance& operator=(Instance&&)      = delete;

    public:
        // Status
        bool hasTools() const;
        bool isRunning() const;
        bool isOpen() const;
        bool isState(InstanceSystem inSystem, InstanceState inState) const;
        bool hasWindow() const;
        bool hasRenderer() const;
        bool hasKerb() const;
        bool hasScreech() const;

        // Lifecycle
        void run(const InstanceCreateInfo& inCreateInfo);
        void start(const InstanceCreateInfo& inCreateInfo);
        std::unique_ptr<Instance> spawn(const InstanceCreateInfo& inCreateInfo);
        void stop();
        Instance& getHost();
        const Instance& getHost() const;
        void frame();
        void setCloseCallback(std::function<void()> inCallback);

        // Tools
        template <class T>
        void addTool(const String& inId)
        {
            storeTool(inId, std::make_unique<T>());
        }

        Tool* getTool(const String& inId);
        const Tool* getTool(const String& inId) const;

        // Telemetry
        const InstanceTelemetry& getTelemetry() const;

        // State
        InstanceState getState(InstanceSystem inSystem) const;
        void setState(InstanceSystem inSystem, InstanceState inState);
        void transport(TransportState inState, TransportSystem inSystem);

        // Scene
        template <class T = Scene>
        std::shared_ptr<T> getScene() const
        {
            std::shared_ptr<Scene> scene = std::atomic_load_explicit(&m_scene.scene, std::memory_order_acquire);

            if (!scene)
            {
                return nullptr;
            }

            return std::static_pointer_cast<T>(scene);
        }

        template <class T, typename... Params>
        void setScene(Params... inParams)
        {
            if (std::shared_ptr<Scene> currentScene = getScene())
            {
                currentScene->unload();
            }

            std::shared_ptr<Scene> scene = std::make_shared<T>(std::forward<Params>(inParams)...);
            scene->setInstance(this);
            scene->load();

            m_scene.stack.clear();
            std::atomic_store_explicit(&m_scene.scene, scene, std::memory_order_release);

            m_scene.observable.next(getScene());
        }

        void setScene(std::shared_ptr<Scene> inScene)
        {
            if (!inScene || getScene() == inScene)
            {
                return;
            }

            inScene->setInstance(this);
            m_scene.stack.clear();
            std::atomic_store_explicit(&m_scene.scene, inScene, std::memory_order_release);

            m_scene.observable.next(getScene());
        }

        void pushScene(std::shared_ptr<Scene> inScene)
        {
            if (!inScene || getScene() == inScene)
            {
                return;
            }

            if (std::shared_ptr<Scene> current = getScene())
            {
                m_scene.stack.push_back(current);
            }

            inScene->setInstance(this);
            std::atomic_store_explicit(&m_scene.scene, inScene, std::memory_order_release);

            m_scene.observable.next(getScene());
        }

        void popScene()
        {
            if (m_scene.stack.empty())
            {
                return;
            }

            std::shared_ptr<Scene> previous = m_scene.stack.back();
            m_scene.stack.pop_back();

            if (previous)
            {
                previous->setInstance(this);
            }

            std::atomic_store_explicit(&m_scene.scene, previous, std::memory_order_release);

            m_scene.observable.next(getScene());
        }

        InstanceSceneSubscription watchScene(
            InstanceSceneSubscription::NextCallback     inNext,
            InstanceSceneSubscription::ErrorCallback    inError    = nullptr,
            InstanceSceneSubscription::CompleteCallback inComplete = nullptr
        );

        // UI
        template <class T = Grid::View>
        std::shared_ptr<T> getView() const
        {
            std::shared_ptr<Grid::View> view = std::atomic_load_explicit(&m_grid.view, std::memory_order_acquire);

            if (!view)
            {
                return nullptr;
            }

            return std::static_pointer_cast<T>(view);
        }

        template <class T, typename... Params>
        void setView(Params... inParams)
        {
            if (std::shared_ptr<Grid::View> previous = getView())
            {
                removeScriptView(previous.get());
            }

            std::shared_ptr<Grid::View> view = std::make_shared<T>(&m_systems.box, std::forward<Params>(inParams)...);
            view->setBox(&m_systems.box);
            view->setInstance(this);
            view->spawn();

            addScriptView(view.get());

            std::atomic_store_explicit(&m_grid.view, view, std::memory_order_release);

            m_grid.observable.next(getView());
        }

        InstanceViewSubscription watchView(
            InstanceViewSubscription::NextCallback     inNext,
            InstanceViewSubscription::ErrorCallback    inError    = nullptr,
            InstanceViewSubscription::CompleteCallback inComplete = nullptr
        );
        void addScriptView(Grid::View* inView);
        void removeScriptView(Grid::View* inView);
        void publishToViews(const Script::Event& inEvent);

        // Window
        Window* getWindow() const;

        // Viewport
        Vec<2, std::uint32_t> getScreenViewport() const;
        Bounds2D getScreenViewportRect() const;
        void setViewTarget(const String& inName, CView* inView, Scene* inWorld = nullptr);
        CView* getViewTargetView(const String& inName) const;

        // Renderer
        Renderer::Instance* getRenderer() const;
        void setRenderer(WindowBackend inBackend);

        // Systems
        Box::Engine& getBox();
        const Box::Engine& getBox() const;
        Kerb::Engine& getKerb();
        const Kerb::Engine& getKerb() const;
        Drift::Engine& getDrift();
        const Drift::Engine& getDrift() const;
        Screech::Engine& getScreech();
        const Screech::Engine& getScreech() const;
        Smoke::Engine& getSmoke();
        const Smoke::Engine& getSmoke() const;

        // Debug
        void pushTrace(const SceneTraceRequest& inRequest);
        void pushTrace(const SceneTraceRequest& inRequest, const Vec4& inColor);

    private:
        // Status
        bool hasSceneFeature(Renderer::RendererFeature inFeature) const;

        // Renderer
        void initRenderer(const Renderer::Settings& inSettings);
        void shutdownRenderer();
        void render();
        void queueBoxPreviews();
        void snapshotRendererState();
        Vec<2, std::uint32_t> getRendererResolution() const;

        // Window
        void initWindow(const WindowSettings& inSettings);
        Controller* windowController() const;

        // Systems
        void initModules(const std::vector<FileSystem::Path>& inModules);
        void shutdownModules();
        void applyTracerApplication() const;
        void applyTracerThread(const char* inRole) const;
        void initBox();
        void shutdownBox();
        void uploadBoxAsset(const Box::Asset* inAsset);
        void shutdownEngines();
        void bindOwner();

        // Scene
        void initScene();
        void shutdownScene();
        void dropScene();
        void bindWorld(Scene* inScene);
        void tickScene();
        void tickViewTargetScenes(Scene* inHost, float inDelta);
        void buildSceneCommands(std::shared_ptr<Scene> inScene);

        // Tools
        void storeTool(const String& inId, std::unique_ptr<Tool> inTool);
        void detachTools();

        // Grid
        void initUI();
        void shutdownUI();
        void tickUI();
        void importViewAssets(const std::shared_ptr<Grid::View>& inView);
        void snapshotScreenViewport(const std::shared_ptr<Grid::View>& inView);
        void snapshotViewTargets();
        void applyViewTargetSizes(const std::map<String, std::pair<std::uint32_t, std::uint32_t>>& inSizes);
        void collectViewportSizes(
            const std::shared_ptr<Grid::View>&                         inView,
            std::map<String, std::pair<std::uint32_t, std::uint32_t>>& outSizes
        ) const;
        void buildUICommands(
            std::shared_ptr<Grid::View>               inView,
            std::vector<Renderer::DrawPoly2DCommand>& ioBuffers,
            std::atomic<std::size_t>&                 ioWriteIndex,
            std::atomic<std::size_t>&                 ioReadIndex
        );
        void appendGridFills(Renderer::DrawPoly2DCommand& outCommand, const Vec2& inViewSize, Grid::View* inView);

    private:
        // Status
        std::atomic<bool>                                                                       m_bIsRunning;
        InstanceFlags                                                                           m_flags;
        InstanceTelemetry                                                                       m_telemetry;
        std::array<std::atomic<InstanceState>, static_cast<std::size_t>(InstanceSystem::Count)> m_states;

        // Application
        InstanceApplication                                                                     m_application;

        // Scene
        InstanceScene                                                                           m_scene;

        // Grid
        InstanceGrid                                                                            m_grid;

        // Window
        InstanceWindow                                                                          m_window;

        // Tools
        std::map<String, std::unique_ptr<Tool>>                                                 m_tools;

        // Systems
        InstanceSystems                                                                         m_systems;

        // Box
        Box::AssetSubscription                                                                  m_boxSubscription;
        Box::PreviewSubscription m_boxPreviewSubscription;

        // Renderer
        InstanceRenderer         m_renderer;
    };
}
