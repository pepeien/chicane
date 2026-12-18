#pragma once

#include <array>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Engine.hpp"
#include "Chicane/Drift/Engine.hpp"
#include "Chicane/Kerb/Engine.hpp"
#include "Chicane/Screech/Manager.hpp"
#include "Chicane/Smoke/Engine.hpp"
#include "Chicane/Core/FileSystem/Path.hpp"
#include "Chicane/Core/Script/Event.hpp"
#include "Chicane/Core/Math/Bounds/2D.hpp"
#include "Chicane/Core/Math/Vec/Vec4.hpp"
#include "Chicane/Core/Window.hpp"

#include "Chicane/Grid/Component/View.hpp"

#include "Chicane/Renderer/Draw/Poly/2D/Command.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Command.hpp"
#include "Chicane/Renderer/Instance.hpp"
#include "Chicane/Renderer/View/Target.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Instance/CreateInfo.hpp"
#include "Chicane/Runtime/Instance/State.hpp"
#include "Chicane/Runtime/Instance/System.hpp"
#include "Chicane/Runtime/Instance/Transport.hpp"
#include "Chicane/Runtime/Instance/ViewTargetBinding.hpp"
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
        using SceneObservable   = EventObservable<std::shared_ptr<Scene>>;
        using SceneSubscription = EventSubscription<std::shared_ptr<Scene>>;
        using ViewObservable    = EventObservable<std::shared_ptr<Grid::View>>;
        using ViewSubscription  = EventSubscription<std::shared_ptr<Grid::View>>;
        using ViewTargetMap     = std::map<String, InstanceViewTargetBinding>;

    public:
        static Instance* sStarting();

    private:
        // Lifecycle
        static void sRegister(Instance* inInstance);
        static void sUnregister(Instance* inInstance);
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
        bool hasTools() const;
        bool isOpen() const;
        bool isState(InstanceSystem inSystem, InstanceState inState) const;
        // Window
        bool hasWindow() const;
        // Renderer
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
        template <class T>
        void addTool(const String& inId)
        {
            storeTool(inId, std::make_unique<T>());
        }
        Tool* getTool(const String& inId);
        const Tool* getTool(const String& inId) const;
        void frame();
        void setCloseCallback(std::function<void()> inCallback);
        // Telemetry
        const InstanceTelemetry& getTelemetry() const;
        // State
        InstanceState getState(InstanceSystem inSystem) const;
        void setState(InstanceSystem inSystem, InstanceState inState);
        void transport(TransportState inState, TransportSystem inSystem);
        template <class T = Scene>
        std::shared_ptr<T> getScene() const
        {
            std::shared_ptr<Scene> scene = std::atomic_load_explicit(&m_scene, std::memory_order_acquire);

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

            m_sceneStack.clear();
            std::atomic_store_explicit(&m_scene, scene, std::memory_order_release);

            m_sceneObservable.next(getScene());
        }
        void setScene(std::shared_ptr<Scene> inScene)
        {
            if (!inScene || getScene() == inScene)
            {
                return;
            }

            inScene->setInstance(this);
            m_sceneStack.clear();
            std::atomic_store_explicit(&m_scene, inScene, std::memory_order_release);

            m_sceneObservable.next(getScene());
        }
        void pushScene(std::shared_ptr<Scene> inScene)
        {
            if (!inScene || getScene() == inScene)
            {
                return;
            }

            if (std::shared_ptr<Scene> current = getScene())
            {
                m_sceneStack.push_back(current);
            }

            inScene->setInstance(this);
            std::atomic_store_explicit(&m_scene, inScene, std::memory_order_release);

            m_sceneObservable.next(getScene());
        }
        void popScene()
        {
            if (m_sceneStack.empty())
            {
                return;
            }

            std::shared_ptr<Scene> previous = m_sceneStack.back();
            m_sceneStack.pop_back();

            if (previous)
            {
                previous->setInstance(this);
            }

            std::atomic_store_explicit(&m_scene, previous, std::memory_order_release);

            m_sceneObservable.next(getScene());
        }
        SceneSubscription watchScene(
            SceneSubscription::NextCallback     inNext,
            SceneSubscription::ErrorCallback    inError    = nullptr,
            SceneSubscription::CompleteCallback inComplete = nullptr
        );
        // UI
        template <class T = Grid::View>
        std::shared_ptr<T> getView() const
        {
            std::shared_ptr<Grid::View> view = std::atomic_load_explicit(&m_view, std::memory_order_acquire);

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

            std::shared_ptr<Grid::View> view = std::make_shared<T>(&m_box, std::forward<Params>(inParams)...);
            view->setBox(&m_box);
            view->setInstance(this);
            addScriptView(view.get());

            std::atomic_store_explicit(&m_view, view, std::memory_order_release);

            m_viewObservable.next(getView());
        }
        ViewSubscription watchView(
            ViewSubscription::NextCallback     inNext,
            ViewSubscription::ErrorCallback    inError    = nullptr,
            ViewSubscription::CompleteCallback inComplete = nullptr
        );
        Window* getWindow() const;
        // Viewport
        Vec<2, std::uint32_t> getScreenViewport() const;
        Bounds2D getScreenViewportRect() const;
        void setViewTarget(const String& inName, CView* inView, Scene* inWorld = nullptr);
        CView* getViewTargetView(const String& inName) const;
        Renderer::Instance* getRenderer() const;
        void setRenderer(WindowBackend inBackend);
        // Systems
        Box::Engine& getBox();
        const Box::Engine& getBox() const;
        Kerb::Engine& getKerb();
        const Kerb::Engine& getKerb() const;
        Drift::Engine& getDrift();
        const Drift::Engine& getDrift() const;
        Screech::Manager& getScreech();
        const Screech::Manager& getScreech() const;
        Smoke::Engine& getSmoke();
        const Smoke::Engine& getSmoke() const;
        void addScriptView(Grid::View* inView);
        void removeScriptView(Grid::View* inView);
        void publishToViews(const Script::Event& inEvent);
        // Debug
        void pushTrace(const SceneTraceRequest& inRequest);
        void pushTrace(const SceneTraceRequest& inRequest, const Vec4& inColor);

    private:
        bool hasSceneFeature(Renderer::RendererFeature inFeature) const;
        // Renderer
        void initRenderer(const Renderer::Settings& inSettings);
        void shutdownRenderer();
        // Window
        void initWindow(const WindowSettings& inSettings);
        // Systems
        void initModules(const std::vector<FileSystem::Path>& inModules);
        void shutdownModules();
        void initBox();
        void shutdownBox();
        void uploadBoxAsset(const Box::Asset* inAsset);
        void initEngines();
        void shutdownEngines();
        void bindOwner();
        void bindWorld(Scene* inScene);
        void render();
        void queueBoxPreviews();
        void snapshotRendererState();
        Vec<2, std::uint32_t> getRendererResolution() const;
        // Scene
        void initScene();
        void shutdownScene();
        void dropScene();
        void storeTool(const String& inId, std::unique_ptr<Tool> inTool);
        void detachTools();
        void tickScene();
        void tickViewTargetScenes(Scene* inHost, float inDelta);
        void buildSceneCommands(std::shared_ptr<Scene> inScene);
        Controller* windowController() const;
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
            std::vector<Grid::Component*>&            ioDrawables,
            std::atomic<std::size_t>&                 ioWriteIndex,
            std::atomic<std::size_t>&                 ioReadIndex
        );

    private:
        std::atomic<bool>                    m_bIsRunning;
        bool                                 m_bStarted             = false;
        std::shared_ptr<const ViewTargetMap> m_publishedViewTargets = std::make_shared<ViewTargetMap>();
        // Status
        InstanceTelemetry                    m_telemetry;
        std::array<std::atomic<InstanceState>, static_cast<std::size_t>(InstanceSystem::Count)> m_states;
        // Scene
        std::shared_ptr<Scene>                                                                  m_scene;
        std::vector<std::shared_ptr<Scene>>                                                     m_sceneStack;
        std::thread                                                                             m_sceneThread;
        std::vector<Renderer::DrawPoly3DCommand>                                                m_sceneCommandBuffers;
        std::vector<std::vector<Renderer::ViewTargetCommand>>                                   m_viewTargetBuffers;
        std::atomic<std::size_t>                                                                m_sceneWriteIndex;
        std::atomic<std::size_t>                                                                m_sceneReadIndex;
        std::atomic<std::size_t>                                                                m_sceneBusyIndex;
        SceneObservable                                                                         m_sceneObservable;
        // Grid
        std::shared_ptr<Grid::View>                                                             m_view;
        std::mutex                                                                              m_scriptViewsMutex;
        std::vector<Grid::View*>                                                                m_scriptViews;
        std::thread                                                                             m_viewThread;
        std::vector<Renderer::DrawPoly2DCommand>                                                m_viewCommandBuffers;
        std::vector<Grid::Component*>                                                           m_viewDrawables;
        std::atomic<std::size_t>                                                                m_viewWriteIndex;
        std::atomic<std::size_t>                                                                m_viewReadIndex;
        std::atomic<std::uint32_t>                                                              m_screenViewportX;
        std::atomic<std::uint32_t>                                                              m_screenViewportY;
        std::atomic<std::uint32_t>                                                              m_screenViewportWidth;
        std::atomic<std::uint32_t>                                                              m_screenViewportHeight;
        ViewObservable                                                                          m_viewObservable;
        // Window
        std::unique_ptr<Window>                                                                 m_window;
        Window*                                                                                 m_spawnParent = nullptr;
        WindowSizeSubscription                  m_windowSizeSubscription;
        Application*                            m_application = nullptr;
        std::function<void()>                   m_onFrame;
        std::function<void()>                   m_onClosed;
        std::map<String, std::unique_ptr<Tool>> m_tools;
        Box::Engine                             m_box;
        Drift::Engine                           m_drift;
        Smoke::Engine                           m_smoke;
        std::unique_ptr<Kerb::Engine>           m_kerb;
        std::unique_ptr<Screech::Manager>       m_screech;
        Box::AssetSubscription                  m_boxSubscription;
        Box::PreviewSubscription                m_boxPreviewSubscription;
        // Renderer
        std::unique_ptr<Renderer::Instance>     m_renderer;
        std::atomic<std::uint16_t>              m_featureFlags;
        std::atomic<std::uint32_t>              m_rendererWidth;
        std::atomic<std::uint32_t>              m_rendererHeight;
    };
}
