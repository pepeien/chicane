#include "Chicane/Runtime/Instance.hpp"
#include "Chicane/Runtime/Application.hpp"
#include "Chicane/Runtime/Tool.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <typeinfo>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Engine.hpp"
#include "Chicane/Box/Asset/Header.hpp"
#include "Chicane/Box/Asset/Preview.hpp"
#include "Chicane/Box/Asset/Preview/Upload.hpp"
#include "Chicane/Box/Font.hpp"
#include "Chicane/Box/Mesh.hpp"
#include "Chicane/Box/Model.hpp"
#include "Chicane/Box/Sky.hpp"
#include "Chicane/Box/Texture.hpp"

#include "Chicane/Core/Log.hpp"
#include "Chicane/Core/Math.hpp"
#include "Chicane/Core/Tracer.hpp"
#include "Chicane/Core/Math/Mat/Mat3.hpp"
#include "Chicane/Core/View/Frustum.hpp"
#include "Chicane/Core/View/Projection/Type.hpp"
#include "Chicane/Core/Math/Mat/Mat4.hpp"
#include "Chicane/Core/Math/Quat/QuatFloat.hpp"
#include "Chicane/Core/Math/Vec/Vec3.hpp"
#include "Chicane/Core/Math/Vertex.hpp"
#include "Chicane/Core/Module.hpp"
#include "Chicane/Core/Worker/Pool.hpp"
#include "Chicane/Core/Time.hpp"

#include "Chicane/Kerb/Engine.hpp"

#include "Chicane/Drift/Engine.hpp"

#include "Chicane/Screech/Engine.hpp"

#include "Chicane/Smoke.hpp"
#include "Chicane/Smoke/Engine.hpp"
#include "Chicane/Smoke/Particle.hpp"

#include "Chicane/Grid/Component/Viewport.hpp"
#include "Chicane/Grid/Style/File.hpp"
#include "Chicane/Grid/Style/Import.hpp"

#include "Chicane/Core/Script/Channel.hpp"

#include "Chicane/Renderer/Debug.hpp"
#include "Chicane/Renderer/Draw/Glyph/Data.hpp"
#include "Chicane/Renderer/Draw/Particle.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Flag.hpp"
#include "Chicane/Renderer/Draw/Poly/Data.hpp"
#include "Chicane/Renderer/Draw/Poly/Mode.hpp"
#include "Chicane/Renderer/Draw/Poly/Topology.hpp"
#include "Chicane/Renderer/Draw/Sky/Kind.hpp"
#include "Chicane/Renderer/Draw/Texture/Data.hpp"
#include "Chicane/Renderer/Frame/Submit.hpp"

#include "Chicane/Runtime/Scene/Actor/Pawn.hpp"
#include "Chicane/Runtime/Scene/Actor/Sky.hpp"
#include "Chicane/Runtime/Scene/Component/Camera.hpp"
#include "Chicane/Runtime/Scene/Component/View.hpp"
#include "Chicane/Runtime/Scene/Component/Light.hpp"
#include "Chicane/Runtime/Scene/Component/Instructor.hpp"
#include "Chicane/Runtime/Scene/Component/Mesh.hpp"
#include "Chicane/Runtime/Scene/Component/Physics.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Box.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Cone.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Cylinder.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Line.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Mesh.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Pyramid.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Rectangle.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Sphere.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Spline.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Utility.hpp"

namespace Chicane
{
    static std::size_t nextSceneWriteIndex(std::size_t inCurrent, std::size_t inBusy, std::size_t inCount)
    {
        if (inCount == 0)
        {
            return 0;
        }

        std::size_t next = (inCurrent + 1) % inCount;
        if (next == inBusy)
        {
            next = (next + 1) % inCount;
        }

        return next;
    }

    static String resolveModelDrawId(Box::Engine& inBox, const Box::AssetReference& inReference)
    {
        const Box::Model* model = inBox.load<Box::Model>(inReference.getSource());
        if (!model)
        {
            model = inBox.load<Box::Model>(Box::Model::DEFAULT_SOURCE);
        }

        if (!model)
        {
            return inReference.getReference();
        }

        return model->getUniqueId(inReference.getReference());
    }

    static View previewView(const CView& inView, std::uint32_t inWidth, std::uint32_t inHeight)
    {
        View        view   = inView.getData();
        const float aspect = inHeight > 0 ? static_cast<float>(inWidth) / static_cast<float>(inHeight) : 1.0f;
        view.clip.x        = inView.getNearClip();
        view.clip.y        = inView.getFarClip();

        const bool bIsOrthographic = static_cast<bool>(inView.getProjectionType() == ViewProjectionType::Orthographic);

        if (bIsOrthographic)
        {
            view.projection = Mat4::sOrtho(
                -static_cast<float>(inWidth),
                static_cast<float>(inWidth),
                -static_cast<float>(inHeight),
                static_cast<float>(inHeight),
                view.clip.x,
                view.clip.y
            );
        }

        if (!bIsOrthographic)
        {
            view.projection =
                Mat4::sPerspective(inView.getFieldOfView() * Math::DEG_TO_RAD, aspect, view.clip.x, view.clip.y);
        }

        return view;
    }

    static void gatherViewTargetMeshes(
        const std::vector<CMesh*>&                    inMeshes,
        const CView*                                  inView,
        const ViewFrustum&                            inFrustum,
        std::vector<Renderer::DrawPoly3DCommandMesh>& outMeshes
    )
    {
        for (CMesh* mesh : inMeshes)
        {
            if (!mesh || !mesh->isDrawable() || !mesh->isVisibleTo(inView))
            {
                continue;
            }

            const bool bIsOutsideFrustum = !has(mesh->rendering, MeshRendering::Uncullable) &&
                                           !mesh->isDescendantOf(inView) && !inFrustum.contains(mesh);
            if (bIsOutsideFrustum)
            {
                continue;
            }

            mesh->appendDrawMeshes(outMeshes);
        }
    }

    static Renderer::DrawPoly3DCommandPoly makeLinePoly(
        Vertex::List inVertices, Renderer::DrawPoly3DFlag inFlags = Renderer::DrawPoly3DFlag::None
    )
    {
        Renderer::DrawPoly3DCommandPoly poly;
        poly.data.mode      = Renderer::DrawPolyMode::Line;
        poly.data.topology  = Renderer::DrawPolyTopology::LineList;
        poly.data.vertices  = std::move(inVertices);
        poly.instance.flags = inFlags;

        return poly;
    }

    static void appendTrace(Vertex::List& outVertices, const SceneTraceRequest& inRequest, const Vec4& inColor)
    {
        if (!inRequest.isValid() || !inRequest.shape)
        {
            return;
        }

        if (const SceneTraceShapeSpline* spline = dynamic_cast<const SceneTraceShapeSpline*>(inRequest.shape.get()))
        {
            for (std::size_t index = 1; index < spline->points.size(); ++index)
            {
                Renderer::Debug::appendSegment(outVertices, spline->points[index - 1], spline->points[index], inColor);
            }

            return;
        }

        if (dynamic_cast<const SceneTraceShapeLine*>(inRequest.shape.get()))
        {
            Renderer::Debug::appendSegment(outVertices, inRequest.origin, inRequest.destination, inColor);

            return;
        }

        if (const SceneTraceShapeRectangle* rectangle =
                dynamic_cast<const SceneTraceShapeRectangle*>(inRequest.shape.get()))
        {
            Renderer::Debug::appendRectangle(
                outVertices,
                inRequest.origin,
                inRequest.destination,
                rectangle->halfExtents,
                inColor
            );

            return;
        }

        if (const SceneTraceShapeCylinder* cylinder =
                dynamic_cast<const SceneTraceShapeCylinder*>(inRequest.shape.get()))
        {
            Renderer::Debug::appendRadial(
                outVertices,
                inRequest.origin,
                inRequest.destination,
                cylinder->getRadiusAt(0.0f),
                cylinder->getRadiusAt(1.0f),
                inColor,
                cylinder->segmentCount
            );

            return;
        }

        if (const SceneTraceShapeCone* cone = dynamic_cast<const SceneTraceShapeCone*>(inRequest.shape.get()))
        {
            const float length = SceneTraceShapeUtility::axisLength(inRequest.origin, inRequest.destination);

            Renderer::Debug::appendRadial(
                outVertices,
                inRequest.origin,
                inRequest.destination,
                cone->getRadiusAt(0.0f, length),
                cone->getRadiusAt(1.0f, length),
                inColor,
                cone->segmentCount
            );

            return;
        }

        if (const SceneTraceShapePyramid* pyramid = dynamic_cast<const SceneTraceShapePyramid*>(inRequest.shape.get()))
        {
            Renderer::Debug::appendPyramid(
                outVertices,
                inRequest.origin,
                inRequest.destination,
                pyramid->getHalfExtentsAt(1.0f),
                inColor
            );

            return;
        }

        if (const SceneTraceShapeBox* box = dynamic_cast<const SceneTraceShapeBox*>(inRequest.shape.get()))
        {
            Renderer::Debug::appendBox(
                outVertices,
                inRequest.origin,
                QuatFloat(1.0f, 0.0f, 0.0f, 0.0f),
                box->halfExtents,
                inColor
            );

            return;
        }

        if (const SceneTraceShapeSphere* sphere = dynamic_cast<const SceneTraceShapeSphere*>(inRequest.shape.get()))
        {
            Renderer::Debug::appendSphere(outVertices, inRequest.origin, sphere->radius, inColor);

            return;
        }

        if (const SceneTraceShapeMesh* mesh = dynamic_cast<const SceneTraceShapeMesh*>(inRequest.shape.get()))
        {
            Renderer::Debug::appendMesh(
                outVertices,
                inRequest.origin,
                inRequest.destination,
                mesh->getVertices(),
                mesh->getIndices(),
                inColor
            );
        }
    }

    static std::mutex             g_instancesMutex;
    static std::vector<Instance*> g_instances;

    void Instance::bindOwner()
    {
        if (m_application.application)
        {
            Application::sBind(m_application.application);
        }
    }

    void Instance::applyTracerApplication() const
    {
        Tracer::sSetApplication(m_application.name);
    }

    void Instance::applyTracerThread(const char* inRole) const
    {
        applyTracerApplication();

        if (!inRole || inRole[0] == '\0')
        {
            return;
        }

        if (m_application.name.isEmpty())
        {
            Tracer::sSetThreadName(inRole);

            return;
        }

        String name = m_application.name;
        name.append(' ');
        name.append(inRole);
        Tracer::sSetThreadName(name);
    }

    void Instance::sRegister(Instance* inInstance)
    {
        if (!inInstance)
        {
            return;
        }

        std::lock_guard<std::mutex> lock(g_instancesMutex);
        if (std::find(g_instances.begin(), g_instances.end(), inInstance) == g_instances.end())
        {
            g_instances.push_back(inInstance);
        }
    }

    void Instance::sUnregister(Instance* inInstance)
    {
        if (!inInstance)
        {
            return;
        }

        std::lock_guard<std::mutex> lock(g_instancesMutex);
        g_instances.erase(std::remove(g_instances.begin(), g_instances.end(), inInstance), g_instances.end());
    }

    void Instance::sFrameAll()
    {
        std::vector<Instance*> instances;
        {
            std::lock_guard<std::mutex> lock(g_instancesMutex);
            instances = g_instances;
        }

        for (Instance* instance : instances)
        {
            if (!instance)
            {
                continue;
            }

            if (!instance->isOpen())
            {
                std::function<void()> onClosed   = std::move(instance->m_application.onClosed);
                instance->m_application.onClosed = nullptr;
                instance->stop();

                if (onClosed)
                {
                    onClosed();
                }

                continue;
            }

            instance->frame();
        }
    }

    void Instance::sStopOthers(Instance* inKeep)
    {
        std::vector<Instance*> others;
        {
            std::lock_guard<std::mutex> lock(g_instancesMutex);
            for (Instance* instance : g_instances)
            {
                if (instance && instance != inKeep)
                {
                    others.push_back(instance);
                }
            }
        }

        for (Instance* instance : others)
        {
            std::function<void()> onClosed   = std::move(instance->m_application.onClosed);
            instance->m_application.onClosed = nullptr;
            instance->stop();

            if (onClosed)
            {
                onClosed();
            }
        }
    }

    static thread_local Instance* g_starting = nullptr;

    Instance* Instance::sStarting()
    {
        return g_starting;
    }

    Instance::Instance(Application& inApplication)
        : m_bIsRunning(false),
          m_flags(InstanceFlags::None),
          m_telemetry({}),
          m_states{},
          m_scene(),
          m_grid(),
          m_boxSubscription({}),
          m_boxPreviewSubscription({})
    {
        m_application.application = &inApplication;

        Script::Channel::setScenePush(
            this,
            [this](const Script::Event& event)
            {
                if (const std::shared_ptr<Scene> scene = getScene())
                {
                    scene->enqueueFromView(event);
                }
            }
        );
    }

    Instance::~Instance()
    {
        stop();
    }

    void Instance::run(const InstanceCreateInfo& inCreateInfo)
    {
        start(inCreateInfo);
        applyTracerThread("Main");

        while (isOpen())
        {
            Tracer::sMarkFrame();
            CH_TRACER_SCOPE_SLICE("Runtime", "Instance", "Frame");

            try
            {
                if (!Window::sPump())
                {
                    break;
                }

                sFrameAll();
                bindOwner();
            }
            catch (const std::exception& exception)
            {
                Log::error(exception.what());
            }
            catch (...)
            {
                Log::error("Unhandled frame error");
            }
        }

        sStopOthers(this);
        stop();
    }

    void Instance::start(const InstanceCreateInfo& inCreateInfo)
    {
        if (has(m_flags, InstanceFlags::Started))
        {
            return;
        }

        m_application.name = inCreateInfo.id.isEmpty() ? String("Chicane") : inCreateInfo.id;
        applyTracerApplication();

        CH_TRACER_SCOPE_SLICE("Runtime", "Instance", "Startup");

        Instance* previous = g_starting;
        g_starting         = this;

        bindOwner();
        sRegister(this);

        initWindow(inCreateInfo.window);
        initRenderer(inCreateInfo.renderer);
        initBox();
        initModules(inCreateInfo.modules);

        m_application.onFrame = inCreateInfo.onFrame;

        if (inCreateInfo.onSetup)
        {
            inCreateInfo.onSetup();
        }

        for (const auto& tool : m_tools)
        {
            if (tool.second)
            {
                tool.second->attach(*this);
            }
        }

        applyTracerApplication();

        g_starting = previous;

        m_bIsRunning.store(true, std::memory_order_seq_cst);
        m_flags |= InstanceFlags::Started;
        initScene();
        initUI();
    }

    std::unique_ptr<Instance> Instance::spawn(const InstanceCreateInfo& inCreateInfo)
    {
        std::unique_ptr<Instance> child = std::make_unique<Instance>(*m_application.application);
        if (inCreateInfo.window.bIsChild)
        {
            child->m_window.spawnParent = m_window.window.get();
        }
        child->start(inCreateInfo);

        return child;
    }

    Instance& Instance::getHost()
    {
        if (m_application.application)
        {
            return m_application.application->getHost();
        }

        return *this;
    }

    const Instance& Instance::getHost() const
    {
        if (m_application.application)
        {
            return m_application.application->getHost();
        }

        return *this;
    }

    bool Instance::hasTools() const
    {
        return !m_tools.empty();
    }

    void Instance::storeTool(const String& inId, std::unique_ptr<Tool> inTool)
    {
        if (!inTool || inId.isEmpty() || m_tools.find(inId) != m_tools.end())
        {
            return;
        }

        Tool* tool = inTool.get();
        m_tools.emplace(inId, std::move(inTool));

        if (has(m_flags, InstanceFlags::Started))
        {
            tool->attach(*this);
        }
    }

    Tool* Instance::getTool(const String& inId)
    {
        const auto found = m_tools.find(inId);
        if (found == m_tools.end())
        {
            return nullptr;
        }

        return found->second.get();
    }

    const Tool* Instance::getTool(const String& inId) const
    {
        const auto found = m_tools.find(inId);
        if (found == m_tools.end())
        {
            return nullptr;
        }

        return found->second.get();
    }

    void Instance::detachTools()
    {
        for (auto tool = m_tools.rbegin(); tool != m_tools.rend(); ++tool)
        {
            if (tool->second)
            {
                tool->second->detach(*this);
            }
        }

        m_tools.clear();
    }

    void Instance::stop()
    {
        if (!has(m_flags, InstanceFlags::Started))
        {
            return;
        }

        CH_TRACER_SCOPE_SLICE("Runtime", "Instance", "Shutdown");

        m_flags &= ~InstanceFlags::Started;
        m_bIsRunning.store(false, std::memory_order_seq_cst);
        m_application.onClosed    = nullptr;
        m_application.onFrame     = nullptr;
        m_window.sizeSubscription = {};

        shutdownScene();
        shutdownUI();
        {
            std::lock_guard<std::mutex> lock(m_grid.scriptMutex);
            m_grid.scriptViews.clear();
        }
        Script::Channel::setScenePush(this, nullptr);
        m_grid.view.reset();
        m_grid.observable.complete();
        detachTools();
        dropScene();
        m_scene.observable.complete();

        shutdownBox();
        shutdownEngines();
        shutdownRenderer();
        m_renderer.instance.reset();
        m_window.window.reset();

        bool bLast = false;
        {
            std::lock_guard<std::mutex> lock(g_instancesMutex);
            bLast =
                std::find(g_instances.begin(), g_instances.end(), this) != g_instances.end() && g_instances.size() == 1;
        }

        sUnregister(this);

        if (bLast)
        {
            shutdownModules();
        }
    }

    void Instance::frame()
    {
        if (!has(m_flags, InstanceFlags::Started) || !isOpen())
        {
            return;
        }

        bindOwner();
        applyTracerApplication();

        m_telemetry.loop.start();
        {
            if (m_window.window)
            {
                Window* focused = Window::sGetFocused();
                if (focused == m_window.window.get())
                {
                    if (Controller* controller = windowController())
                    {
                        CH_TRACER_SCOPE_SLICE("Runtime", "Frame", "Controller");
                        controller->repeat();
                    }
                }
            }

            render();

            if (m_application.onFrame)
            {
                CH_TRACER_SCOPE_SLICE("Runtime", "Frame", "Game");
                m_application.onFrame();
            }

            m_telemetry.renderer.frame.set(m_renderer.instance ? m_renderer.instance->getGpuDelta() : 0.0f);
        }
        m_telemetry.loop.end();
    }

    bool Instance::isOpen() const
    {
        return m_window.window && m_window.window->isOpen();
    }

    void Instance::setCloseCallback(std::function<void()> inCallback)
    {
        m_application.onClosed = std::move(inCallback);
    }

    void Instance::render()
    {
        CH_TRACER_SCOPE_SLICE("Runtime", "Instance", "Render");

        snapshotRendererState();
        queueBoxPreviews();

        if (!m_renderer.instance)
        {
            return;
        }

        Renderer::DrawPoly3DCommand              scene;
        std::vector<Renderer::ViewTargetCommand> views;
        Renderer::DrawPoly2DCommand              ui;
        Renderer::FrameSubmit                    submit;

        if (!isState(InstanceSystem::Render, InstanceState::Paused))
        {
            const std::size_t sceneIndex = m_scene.readIndex.load(std::memory_order_acquire);
            m_scene.busyIndex.store(sceneIndex, std::memory_order_release);

            scene = m_scene.commandBuffers.at(sceneIndex);
            views = m_scene.viewTargetBuffers.at(sceneIndex);

            m_scene.busyIndex.store(m_scene.commandBuffers.size(), std::memory_order_release);

            if (!m_grid.commandBuffers.empty())
            {
                ui = m_grid.commandBuffers.at(m_grid.readIndex.load(std::memory_order_acquire));
            }

            submit.scene = &scene;
            submit.views = &views;
            submit.ui    = &ui;
        }

        m_renderer.instance->render(submit);
    }

    void Instance::queueBoxPreviews()
    {
        if (!m_renderer.instance)
        {
            return;
        }

        std::vector<Box::PreviewUpload> pending;
        m_systems.box.drainPreviews(pending);

        for (const Box::PreviewUpload& upload : pending)
        {
            if (!upload.image)
            {
                continue;
            }

            Renderer::DrawTextureData data;
            data.reference     = upload.reference;
            data.image         = upload.image;
            data.bIsStreamable = false;

            m_renderer.instance->queueTexture(data);
        }
    }

    void Instance::snapshotRendererState()
    {
        CH_TRACER_SCOPE_SLICE("Runtime", "Instance", "Snapshot");

        if (!m_renderer.instance)
        {
            m_renderer.featureFlags.store(0, std::memory_order_relaxed);
            m_renderer.width.store(0, std::memory_order_relaxed);
            m_renderer.height.store(0, std::memory_order_relaxed);

            return;
        }

        const Vec<2, std::uint32_t> resolution = m_renderer.instance->getResolution();

        m_renderer.featureFlags.store(
            static_cast<std::uint16_t>(m_renderer.instance->getFeature()),
            std::memory_order_relaxed
        );
        m_renderer.width.store(resolution.x, std::memory_order_relaxed);
        m_renderer.height.store(resolution.y, std::memory_order_relaxed);
    }

    bool Instance::hasSceneFeature(Renderer::RendererFeature inFeature) const
    {
        return (static_cast<Renderer::RendererFeature>(m_renderer.featureFlags.load(std::memory_order_relaxed)) &
                inFeature) == inFeature;
    }

    Vec<2, std::uint32_t> Instance::getRendererResolution() const
    {
        return {m_renderer.width.load(std::memory_order_relaxed), m_renderer.height.load(std::memory_order_relaxed)};
    }

    const InstanceTelemetry& Instance::getTelemetry() const
    {
        return m_telemetry;
    }

    InstanceState Instance::getState(InstanceSystem inSystem) const
    {
        const std::size_t index = static_cast<std::size_t>(inSystem);
        if (index >= m_states.size())
        {
            return InstanceState::Idle;
        }

        return m_states[index].load(std::memory_order_relaxed);
    }

    bool Instance::isState(InstanceSystem inSystem, InstanceState inState) const
    {
        return getState(inSystem) == inState;
    }

    void Instance::setState(InstanceSystem inSystem, InstanceState inState)
    {
        const std::size_t index = static_cast<std::size_t>(inSystem);
        if (index >= m_states.size())
        {
            return;
        }

        m_states[index].store(inState, std::memory_order_relaxed);
    }

    void Instance::transport(TransportState inState, TransportSystem inSystem)
    {
        const std::uint8_t mask = static_cast<std::uint8_t>(inSystem);
        if ((mask & (mask - 1)) != 0)
        {
            const std::uint8_t scene = static_cast<std::uint8_t>(TransportSystem::Scene);

            auto apply = [&](std::uint8_t bit)
            {
                if ((mask & bit) != 0)
                {
                    transport(inState, static_cast<TransportSystem>(bit));
                }
            };

            if (inState == TransportState::Stop)
            {
                for (std::uint8_t bit = 1; bit != 0; bit = static_cast<std::uint8_t>(bit << 1))
                {
                    if (bit != scene)
                    {
                        apply(bit);
                    }
                }

                apply(scene);

                return;
            }

            apply(scene);

            for (std::uint8_t bit = 1; bit != 0; bit = static_cast<std::uint8_t>(bit << 1))
            {
                if (bit != scene)
                {
                    apply(bit);
                }
            }

            return;
        }

        switch (inSystem)
        {
        case TransportSystem::All:
            return;

        case TransportSystem::Scene:
            switch (inState)
            {
            case TransportState::Play:
                setState(InstanceSystem::Scene, InstanceState::Playing);

                return;

            case TransportState::Pause:
                setState(InstanceSystem::Scene, InstanceState::Paused);

                return;

            case TransportState::Stop:
                setState(InstanceSystem::Scene, InstanceState::Paused);

                if (std::shared_ptr<Scene> scene = getScene())
                {
                    scene->runOnOwner(
                        [this, scene]()
                        {
                            const FileSystem::Path filepath = scene->getFilepath();
                            if (!filepath.isEmpty())
                            {
                                scene->open(filepath);
                            }

                            setState(InstanceSystem::Scene, InstanceState::Playing);
                        }
                    );

                    return;
                }

                setState(InstanceSystem::Scene, InstanceState::Playing);

                return;
            }

            return;

        case TransportSystem::Physics:
            switch (inState)
            {
            case TransportState::Play:
                setState(InstanceSystem::Physics, InstanceState::Playing);

                return;

            case TransportState::Pause:
            case TransportState::Stop:
                setState(InstanceSystem::Physics, InstanceState::Paused);

                return;
            }

            return;

        case TransportSystem::Animation:
            switch (inState)
            {
            case TransportState::Play:
                setState(InstanceSystem::Animation, InstanceState::Playing);

                return;

            case TransportState::Pause:
            case TransportState::Stop:
                setState(InstanceSystem::Animation, InstanceState::Paused);

                return;
            }

            return;

        case TransportSystem::Audio:
            switch (inState)
            {
            case TransportState::Play:
                setState(InstanceSystem::Audio, InstanceState::Playing);

                m_systems.screech.resume();

                return;

            case TransportState::Pause:
                setState(InstanceSystem::Audio, InstanceState::Paused);

                m_systems.screech.pause();

                return;

            case TransportState::Stop:
                setState(InstanceSystem::Audio, InstanceState::Paused);

                m_systems.screech.stop();

                return;
            }

            return;

        case TransportSystem::UI:
            switch (inState)
            {
            case TransportState::Play:
            case TransportState::Stop:
                setState(InstanceSystem::UI, InstanceState::Playing);

                return;

            case TransportState::Pause:
                setState(InstanceSystem::UI, InstanceState::Paused);

                return;
            }

            return;
        }
    }

    InstanceSceneSubscription Instance::watchScene(
        InstanceSceneSubscription::NextCallback     inNext,
        InstanceSceneSubscription::ErrorCallback    inError,
        InstanceSceneSubscription::CompleteCallback inComplete
    )
    {
        return m_scene.observable.subscribe(inNext, inError, inComplete).next(getScene());
    }

    InstanceViewSubscription Instance::watchView(
        InstanceViewSubscription::NextCallback     inNext,
        InstanceViewSubscription::ErrorCallback    inError,
        InstanceViewSubscription::CompleteCallback inComplete
    )
    {
        return m_grid.observable.subscribe(inNext, inError, inComplete).next(getView());
    }

    bool Instance::hasWindow() const
    {
        return m_window.window && m_window.window.get() != nullptr;
    }

    Window* Instance::getWindow() const
    {
        if (!hasWindow())
        {
            return nullptr;
        }

        return m_window.window.get();
    }

    Vec<2, std::uint32_t> Instance::getScreenViewport() const
    {
        const std::uint32_t width  = m_grid.screenWidth.load(std::memory_order_relaxed);
        const std::uint32_t height = m_grid.screenHeight.load(std::memory_order_relaxed);

        if (width > 0 && height > 0)
        {
            return {width, height};
        }

        return getRendererResolution();
    }

    Bounds2D Instance::getScreenViewportRect() const
    {
        const std::uint32_t width  = m_grid.screenWidth.load(std::memory_order_relaxed);
        const std::uint32_t height = m_grid.screenHeight.load(std::memory_order_relaxed);

        if (width == 0 || height == 0)
        {
            return {};
        }

        const std::uint32_t x = m_grid.screenX.load(std::memory_order_relaxed);
        const std::uint32_t y = m_grid.screenY.load(std::memory_order_relaxed);

        Bounds2D result = {};
        result.set(
            static_cast<float>(y),
            static_cast<float>(x),
            static_cast<float>(y + height),
            static_cast<float>(x + width)
        );

        return result;
    }

    bool Instance::hasRenderer() const
    {
        return getRenderer() != nullptr;
    }

    Renderer::Instance* Instance::getRenderer() const
    {
        return m_renderer.instance.get();
    }

    Box::Engine& Instance::getBox()
    {
        return m_systems.box;
    }

    const Box::Engine& Instance::getBox() const
    {
        return m_systems.box;
    }

    bool Instance::hasKerb() const
    {
        return true;
    }

    Kerb::Engine& Instance::getKerb()
    {
        return m_systems.kerb;
    }

    const Kerb::Engine& Instance::getKerb() const
    {
        return m_systems.kerb;
    }

    Drift::Engine& Instance::getDrift()
    {
        return m_systems.drift;
    }

    const Drift::Engine& Instance::getDrift() const
    {
        return m_systems.drift;
    }

    bool Instance::hasScreech() const
    {
        return true;
    }

    Screech::Engine& Instance::getScreech()
    {
        return m_systems.screech;
    }

    const Screech::Engine& Instance::getScreech() const
    {
        return m_systems.screech;
    }

    void Instance::addScriptView(Grid::View* inView)
    {
        if (!inView)
        {
            return;
        }

        std::lock_guard<std::mutex> lock(m_grid.scriptMutex);
        if (std::find(m_grid.scriptViews.begin(), m_grid.scriptViews.end(), inView) != m_grid.scriptViews.end())
        {
            return;
        }

        m_grid.scriptViews.push_back(inView);
    }

    void Instance::removeScriptView(Grid::View* inView)
    {
        std::lock_guard<std::mutex> lock(m_grid.scriptMutex);
        m_grid.scriptViews.erase(
            std::remove(m_grid.scriptViews.begin(), m_grid.scriptViews.end(), inView),
            m_grid.scriptViews.end()
        );
    }

    void Instance::publishToViews(const Script::Event& inEvent)
    {
        std::lock_guard<std::mutex> lock(m_grid.scriptMutex);
        for (Grid::View* view : m_grid.scriptViews)
        {
            if (view)
            {
                view->enqueueFromScene(inEvent);
            }
        }
    }

    Smoke::Engine& Instance::getSmoke()
    {
        return m_systems.smoke;
    }

    const Smoke::Engine& Instance::getSmoke() const
    {
        return m_systems.smoke;
    }

    void Instance::bindWorld(Scene* inScene)
    {
        if (inScene)
        {
            inScene->setInstance(this);
        }
    }

    void Instance::setRenderer(WindowBackend inBackend)
    {
        if (!hasWindow())
        {
            return;
        }

        shutdownRenderer();

        m_window.window->setBackend(inBackend);
    }

    void Instance::initWindow(const WindowSettings& inSettings)
    {
        if (!hasWindow())
        {
            if (m_window.spawnParent)
            {
                m_window.window = m_window.spawnParent->spawn(inSettings);
            }

            if (!m_window.window)
            {
                m_window.window = Window::open(inSettings);
            }

            m_window.spawnParent = nullptr;
        }

        if (inSettings.position.x != 0 || inSettings.position.y != 0)
        {
            m_window.window->setPosition(inSettings.position);
        }

        m_window.window->watchEvent(
            [this](const WindowEvent& inEvent)
            {
                if (std::shared_ptr<Grid::View> view = getView())
                {
                    view->post(inEvent);

                    if (m_window.window && !m_window.window->isFocused())
                    {
                        m_window.window->setCursor(view->getPointer());
                    }
                }
            }
        );
        m_window.window->watchBackend(
            [this](WindowBackend)
            {
                if (Renderer::Instance* renderer = getRenderer())
                {
                    renderer->reloadBackend();
                }
            }
        );
    }

    void Instance::initRenderer(const Renderer::Settings& inSettings)
    {
        if (m_renderer.instance || !hasWindow())
        {
            return;
        }

        m_renderer.instance = std::make_unique<Renderer::Instance>();
        m_renderer.instance->init(inSettings);
        m_renderer.instance->setWindow(m_window.window.get());
        snapshotRendererState();
    }

    void Instance::shutdownRenderer()
    {
        if (!m_renderer.instance)
        {
            return;
        }

        m_renderer.instance->shutdown();
    }

    void Instance::initModules(const std::vector<FileSystem::Path>& inModules)
    {
        for (const FileSystem::Path& path : inModules)
        {
            if (path.isEmpty())
            {
                continue;
            }

            Module::load(path);
        }
    }

    void Instance::shutdownModules()
    {
        Module::unloadAll();
    }

    void Instance::uploadBoxAsset(const Box::Asset* inAsset)
    {
        if (!inAsset || !m_renderer.instance)
        {
            return;
        }

        if (typeid(*inAsset) == typeid(Box::Model))
        {
            const Box::Model* model = static_cast<const Box::Model*>(inAsset);

            for (const auto& [id, polygon] : model->getData())
            {
                Renderer::DrawPolyData data;
                data.reference = model->getUniqueId(id);
                data.mode      = Renderer::DrawPolyMode::Fill;
                data.vertices  = polygon.vertices;
                data.indices   = polygon.indices;
                m_renderer.instance->queuePoly(data);
            }

            return;
        }

        if (typeid(*inAsset) == typeid(Box::Texture))
        {
            const Box::Texture* texture = static_cast<const Box::Texture*>(inAsset);
            const std::size_t   count   = std::max<std::size_t>(1, texture->getFrameCount());

            for (std::size_t i = 0; i < count; i++)
            {
                Renderer::DrawTextureData data;
                data.reference     = texture->getFrameId(i);
                data.image         = texture->getFrame(i).lock();
                data.mips          = texture->getMipChain(i);
                data.bIsStreamable = true;
                m_renderer.instance->queueTexture(data);
            }

            return;
        }

        if (typeid(*inAsset) == typeid(Box::Font))
        {
            const Box::Font* font = static_cast<const Box::Font*>(inAsset);

            for (const Box::FontFamily* instance : font->getInstances())
            {
                if (!instance)
                {
                    continue;
                }

                for (const auto& [code, glyph] : instance->getGlyphs())
                {
                    if (glyph.curves.empty())
                    {
                        continue;
                    }

                    Renderer::DrawGlyphData data;
                    data.reference = glyph.name;
                    data.boundsMin = glyph.boundsMin;
                    data.boundsMax = glyph.boundsMax;

                    data.points.reserve(glyph.curves.size() * 3);
                    for (const Box::FontGlyphCurve& curve : glyph.curves)
                    {
                        data.points.push_back(curve.start);
                        data.points.push_back(curve.control);
                        data.points.push_back(curve.end);
                    }

                    m_renderer.instance->queueGlyph(data);
                }
            }
        }
    }

    void Instance::initBox()
    {
        m_boxSubscription        = m_systems.box.watch([this](const Box::Asset* inAsset) { uploadBoxAsset(inAsset); });
        m_boxPreviewSubscription = m_systems.box.watchPreview(
            [this](const Box::AssetPreview* inPreview)
            {
                if (!inPreview || !inPreview->image || !m_renderer.instance)
                {
                    return;
                }

                Renderer::DrawTextureData data;
                data.reference     = inPreview->textureId();
                data.image         = inPreview->image;
                data.bIsStreamable = false;
                m_renderer.instance->queueTexture(data);
            }
        );

        for (const Box::Asset* asset : m_systems.box.getLoaded())
        {
            uploadBoxAsset(asset);
        }

        m_systems.box.load(Box::Font::DEFAULT_SOURCE);
        m_systems.box.load(Box::Model::DEFAULT_SOURCE);
        m_systems.box.load(Box::Mesh::SPHERE_SOURCE);
        m_systems.box.load(Box::Texture::DEFAULT_SOURCE);

        if (m_renderer.instance)
        {
            if (const Box::Model* model = m_systems.box.load<Box::Model>(Box::Model::DEFAULT_SOURCE))
            {
                m_renderer.instance->setFallbackPoly(model->getUniqueId(Box::Model::DEFAULT_REFERENCE));
            }

            m_renderer.instance->setFallbackTexture(Box::Texture::DEFAULT_REFERENCE);
            queueBoxPreviews();
            m_renderer.instance->uploadQueued();
        }
    }

    void Instance::shutdownBox()
    {
        m_boxSubscription.complete();
        m_boxPreviewSubscription.complete();
    }

    void Instance::shutdownEngines()
    {
        m_systems.screech.stop();
        m_systems.drift.clear();
        m_systems.smoke.clear();
    }

    void Instance::initScene()
    {
        m_scene.thread = std::thread(&Instance::tickScene, this);
    }

    void Instance::shutdownScene()
    {
        if (m_scene.thread.joinable())
        {
            m_scene.thread.join();
        }
    }

    void Instance::dropScene()
    {
        std::shared_ptr<Scene> scene = getScene();
        m_scene.stack.clear();
        std::atomic_store_explicit(&m_scene.scene, std::shared_ptr<Scene>(), std::memory_order_release);
        m_scene.observable.next(nullptr);
        std::atomic_store(&m_grid.viewTargets, std::make_shared<const InstanceViewTargetMap>());

        if (scene)
        {
            scene->claim();
            scene->unload();
            if (scene->getInstance() == this)
            {
                scene->setInstance(nullptr);
            }
        }
    }

    void Instance::tickScene()
    {
        bindOwner();
        applyTracerThread("Scene");

        Telemetry telemetry = {};

        while (m_bIsRunning)
        {
            telemetry.start();
            try
            {
                m_systems.box.pump();

                std::shared_ptr<Scene> scene = getScene();

                if (!scene || !m_bIsRunning.load(std::memory_order_seq_cst))
                {
                    std::this_thread::yield();
                    telemetry.end();

                    continue;
                }

                CH_TRACER_SCOPE_SLICE("Runtime", "Scene", "Loop");

                scene->claim();
                scene->pumpEvents();

                if (!isState(InstanceSystem::Physics, InstanceState::Paused))
                {
                    m_telemetry.physics.start();
                    {
                        m_systems.kerb.tick(telemetry.frame.delta * 0.001f);
                    }
                    m_telemetry.physics.end();
                }

                if (!isState(InstanceSystem::Animation, InstanceState::Paused))
                {
                    m_telemetry.animation.start();
                    {
                        m_systems.drift.tick(telemetry.frame.delta);
                    }
                    m_telemetry.animation.end();
                }

                m_telemetry.scene.start();
                {
                    scene->tick(telemetry.frame.delta);

                    if (!isState(InstanceSystem::Scene, InstanceState::Paused))
                    {
                        tickViewTargetScenes(scene.get(), telemetry.frame.delta);
                        m_systems.smoke.tick(telemetry.frame.delta * 0.001f);
                    }
                }
                m_telemetry.scene.end();

                buildSceneCommands(scene);

                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            catch (const std::exception& exception)
            {
                Log::error(exception.what());
            }
            catch (...)
            {
                Log::error("Unhandled scene error");
            }
            telemetry.end();
        }
    }

    void Instance::tickViewTargetScenes(Scene* inHost, float inDelta)
    {
        const std::shared_ptr<const InstanceViewTargetMap> targets = std::atomic_load(&m_grid.viewTargets);
        if (!targets)
        {
            return;
        }

        std::unordered_set<Scene*> extra;
        for (const auto& [name, binding] : *targets)
        {
            if (!binding.view)
            {
                continue;
            }

            Scene* viewScene = binding.view ? binding.view->getScene() : nullptr;
            Scene* world     = binding.world ? binding.world : viewScene;
            if (viewScene && viewScene != inHost)
            {
                extra.insert(viewScene);
            }
            if (world && world != inHost)
            {
                extra.insert(world);
            }
        }

        for (Scene* viewScene : extra)
        {
            bindWorld(viewScene);
            viewScene->claim();
            viewScene->pumpEvents();
            viewScene->tick(inDelta);
        }
    }

    Controller* Instance::windowController() const
    {
        Window* window = m_window.window.get();
        if (!window)
        {
            return nullptr;
        }

        const auto fromScene = [window](const std::shared_ptr<Scene>& inScene) -> Controller*
        {
            if (!inScene)
            {
                return nullptr;
            }

            Director* director = inScene->getDirector();
            if (!director)
            {
                return nullptr;
            }

            return director->controllerFor(window);
        };

        if (Controller* controller = fromScene(getScene()))
        {
            return controller;
        }

        for (auto it = m_scene.stack.rbegin(); it != m_scene.stack.rend(); ++it)
        {
            if (Controller* controller = fromScene(*it))
            {
                return controller;
            }
        }

        return nullptr;
    }

    void Instance::buildSceneCommands(std::shared_ptr<Scene> inScene)
    {
        if (!inScene)
        {
            return;
        }

        CH_TRACER_SCOPE_SLICE("Runtime", "Scene", "Commands");

        const std::size_t index = m_scene.writeIndex.load(std::memory_order_relaxed);

        Renderer::DrawPoly3DCommand& command = m_scene.commandBuffers.at(index);
        command.clear();

        CCamera*                    activeCamera       = nullptr;
        CCamera*                    fallbackCamera     = nullptr;
        const Vec<2, std::uint32_t> screenViewport     = getScreenViewport();
        const Vec<2, std::uint32_t> rendererResolution = getRendererResolution();

        if (Controller* controller = windowController())
        {
            if (APawn* pawn = const_cast<APawn*>(controller->getPawn<APawn>()))
            {
                for (Object* attachment : pawn->getAttachments())
                {
                    CCamera* camera = dynamic_cast<CCamera*>(attachment);
                    if (!camera || !camera->isActive())
                    {
                        continue;
                    }

                    camera->onResize(screenViewport);
                    command.camera = camera->getData();
                    activeCamera   = camera;

                    break;
                }
            }
        }

        for (CCamera* camera : inScene->getActiveComponents<CCamera>())
        {
            if (activeCamera)
            {
                break;
            }

            if (camera->isTransient())
            {
                fallbackCamera = camera;

                continue;
            }

            camera->onResize(screenViewport);

            command.camera = camera->getData();

            activeCamera = camera;
        }

        if (!activeCamera && fallbackCamera)
        {
            fallbackCamera->onResize(screenViewport);

            command.camera = fallbackCamera->getData();

            activeCamera = fallbackCamera;
        }

        for (CLight* light : inScene->getActiveComponents<CLight>())
        {
            light->onResize(rendererResolution);

            command.lights.push_back(light->getLight());
        }

        std::vector<CMesh*>        candidateMeshes;
        std::unordered_set<CMesh*> submittedMeshes;

        auto addCandidateMesh = [&](CMesh* mesh)
        {
            if (mesh && mesh->isDrawable() && submittedMeshes.insert(mesh).second)
            {
                candidateMeshes.push_back(mesh);
            }
        };

        const bool bHasActiveCamera = static_cast<bool>(activeCamera != nullptr);

        if (bHasActiveCamera)
        {
            inScene->forEachInFrustum(
                activeCamera->getFrustum(),
                [&addCandidateMesh](Object* object)
                {
                    if (CMesh* mesh = dynamic_cast<CMesh*>(object))
                    {
                        addCandidateMesh(mesh);
                    }
                }
            );

            std::vector<Object*> attached = {activeCamera};
            while (!attached.empty())
            {
                Object* object = attached.back();
                attached.pop_back();
                if (!object)
                {
                    continue;
                }

                if (CMesh* mesh = dynamic_cast<CMesh*>(object))
                {
                    addCandidateMesh(mesh);
                }

                const std::vector<Object*>& children = object->getAttachments();
                attached.insert(attached.end(), children.begin(), children.end());
            }

            for (CMesh* mesh : inScene->getActiveComponents<CMesh>())
            {
                if (mesh && has(mesh->rendering, MeshRendering::Uncullable))
                {
                    addCandidateMesh(mesh);
                }
            }
        }

        if (!bHasActiveCamera)
        {
            for (CMesh* mesh : inScene->getActiveComponents<CMesh>())
            {
                addCandidateMesh(mesh);
            }
        }

        auto emitMesh = [&command, activeCamera](CMesh* mesh)
        {
            if (!mesh->isVisibleTo(activeCamera))
            {
                return;
            }

            const bool bIsAttachedToCamera = activeCamera != nullptr && mesh->isDescendantOf(activeCamera);
            const bool bIsCulled           = !has(mesh->rendering, MeshRendering::Uncullable) && !bIsAttachedToCamera &&
                                   activeCamera != nullptr && !activeCamera->canSee(mesh);
            if (bIsCulled)
            {
                return;
            }

            mesh->appendDrawMeshes(command.meshes);
        };

        static constexpr std::size_t kParallelMeshCommandCount = 256;
        if (candidateMeshes.size() >= kParallelMeshCommandCount)
        {
            unsigned cores = std::thread::hardware_concurrency();
            if (cores < 1)
            {
                cores = 1;
            }

            const std::size_t workers = std::min(candidateMeshes.size(), static_cast<std::size_t>(cores));
            std::vector<Renderer::DrawPoly3DCommandMesh::List> chunks(workers);
            WorkerPool::sParallel(
                workers,
                [&candidateMeshes, &chunks, activeCamera, workers](std::size_t worker)
                {
                    const std::size_t                      begin = (candidateMeshes.size() * worker) / workers;
                    const std::size_t                      end   = (candidateMeshes.size() * (worker + 1)) / workers;
                    Renderer::DrawPoly3DCommandMesh::List& out   = chunks[worker];
                    out.reserve(end - begin);

                    for (std::size_t index = begin; index < end; index++)
                    {
                        CMesh* mesh = candidateMeshes[index];
                        if (!mesh->isVisibleTo(activeCamera))
                        {
                            continue;
                        }

                        const bool bIsAttachedToCamera = activeCamera != nullptr && mesh->isDescendantOf(activeCamera);
                        const bool bIsCulled           = !has(mesh->rendering, MeshRendering::Uncullable) &&
                                               !bIsAttachedToCamera && activeCamera != nullptr &&
                                               !activeCamera->canSee(mesh);
                        if (bIsCulled)
                        {
                            continue;
                        }

                        mesh->appendDrawMeshes(out);
                    }
                }
            );

            std::size_t totalCommandMeshes = 0;
            for (const auto& list : chunks)
            {
                totalCommandMeshes += list.size();
            }
            command.meshes.reserve(command.meshes.size() + totalCommandMeshes);
            for (auto& list : chunks)
            {
                for (auto& subcommand : list)
                {
                    command.meshes.emplace_back(std::move(subcommand));
                }
            }
        }
        else
        {
            for (CMesh* mesh : candidateMeshes)
            {
                emitMesh(mesh);
            }
        }

        for (ASky* sky : inScene->getActors<ASky>())
        {
            const Box::Sky* asset = sky->getSky();
            if (!asset)
            {
                continue;
            }

            Renderer::DrawSkyData data;
            data.reference  = asset->getFilepath();
            data.model      = resolveModelDrawId(m_systems.box, asset->getModel());
            data.kind       = asset->getKind() == Box::SkyKind::Panorama ? Renderer::DrawSkyKind::Panorama
                                                                         : Renderer::DrawSkyKind::Cube;
            data.exposure   = sky->getExposure();
            data.bIsVisible = sky->isVisible();

            for (const Box::AssetReference& texture : asset->getTextures())
            {
                data.textures.push_back(texture.getReference());
            }

            command.sky = data;
        }

        for (const Smoke::Particle& particle : m_systems.smoke.getParticles())
        {
            Renderer::DrawParticle draw;
            draw.positionRotation = Vec4(particle.position, particle.rotation);
            draw.sizeAge          = Vec4(particle.size.x, particle.size.y, particle.age, particle.additive);
            draw.color            = particle.color;
            draw.axis             = Vec4(particle.axis, 0.0f);

            command.particles.push_back(draw);
        }

        Vertex::List debugLines;
        Vertex::List skyLines;
        if (hasSceneFeature(Renderer::RendererFeature::Traces))
        {
            for (CInstructor* instructor : inScene->getActiveComponents<CInstructor>())
            {
                if (!instructor)
                {
                    continue;
                }

                std::vector<Vec3> points;
                instructor->collectPath(points);
                if (points.size() < 2)
                {
                    continue;
                }

                appendTrace(debugLines, SceneTraceRequest::sSpline(points), Renderer::Debug::TRACE_COLOR);
            }
        }

        if (hasSceneFeature(Renderer::RendererFeature::Bounds))
        {
            for (Actor* actor : inScene->getActors())
            {
                if (!actor)
                {
                    continue;
                }

                Renderer::Debug::appendBounds(debugLines, actor->getBounds(), Renderer::Debug::BOUNDS_COLOR);
            }
        }

        if (hasSceneFeature(Renderer::RendererFeature::Colliders))
        {
            for (CPhysics* physics : inScene->getComponents<CPhysics>())
            {
                if (!physics)
                {
                    continue;
                }

                physics->appendDebugWireframe(debugLines, Renderer::Debug::COLLIDER_COLOR);
            }
        }

        if (hasSceneFeature(Renderer::RendererFeature::Wireframe))
        {
            for (ASky* sky : inScene->getActors<ASky>())
            {
                const Box::Sky* asset = sky ? sky->getSky() : nullptr;
                if (!sky || sky->isTransient() || !asset)
                {
                    continue;
                }

                const Box::Model* model = m_systems.box.load<Box::Model>(asset->getModel().getSource());
                if (!model)
                {
                    continue;
                }

                const Box::ModelParsed& parsed = model->getModel(asset->getModel().getReference());
                if (parsed.vertices.empty())
                {
                    continue;
                }

                const Vec3  cameraPos = activeCamera ? activeCamera->getTranslation() : sky->getTranslation();
                const float clip      = activeCamera ? std::max(activeCamera->getFarClip(), 1.0f) : 1000.0f;
                const float scale     = clip * (0.99f / std::sqrt(3.0f));

                Mat4 transform = Mat4::sTranslate(cameraPos) * Mat4::sScale(Vec3(scale));
                transform      = transform * parsed.transform.getMatrix();

                Renderer::Debug::appendMesh(
                    skyLines,
                    transform,
                    parsed.vertices,
                    parsed.indices,
                    Renderer::Debug::MESH_COLOR
                );
            }
        }

        Vertex::List skeletonLines;
        if (hasSceneFeature(Renderer::RendererFeature::Skeletons))
        {
            for (CMesh* mesh : inScene->getComponents<CMesh>())
            {
                if (!mesh)
                {
                    continue;
                }

                mesh->appendDebugWireframe(
                    skeletonLines,
                    command.meshes,
                    Box::Model::SPHERE_REFERENCE,
                    Renderer::Debug::SKELETON_COLOR
                );
            }
        }

        if (!debugLines.empty())
        {
            command.polys.push_back(makeLinePoly(std::move(debugLines)));
        }

        if (!skyLines.empty())
        {
            command.polys.push_back(makeLinePoly(std::move(skyLines), Renderer::DrawPoly3DFlag::Foreground));
        }

        if (!skeletonLines.empty())
        {
            command.polys.push_back(makeLinePoly(std::move(skeletonLines), Renderer::DrawPoly3DFlag::Foreground));
        }

        std::vector<std::pair<String, InstanceViewTargetBinding>> requests;
        {
            const std::shared_ptr<const InstanceViewTargetMap> targets = std::atomic_load(&m_grid.viewTargets);
            requests.reserve(targets->size());
            for (const auto& [name, binding] : *targets)
            {
                requests.emplace_back(name, binding);
            }
        }

        std::vector<Renderer::ViewTargetCommand>& views = m_scene.viewTargetBuffers.at(index);
        views.clear();

        std::vector<std::pair<String, InstanceViewTargetBinding>> pending;
        pending.reserve(requests.size());
        for (const auto& [name, binding] : requests)
        {
            if (!binding.view || !binding.view->getScene())
            {
                continue;
            }

            if (name.equals(Renderer::SCREEN_TARGET_ID) || binding.width == 0 || binding.height == 0)
            {
                continue;
            }

            pending.emplace_back(name, binding);
        }

        std::vector<Renderer::ViewTargetCommand> built(pending.size());
        WorkerPool::sParallel(
            pending.size(),
            [this, &pending, &command, &built, inScene](std::size_t index)
            {
                const String&                    name      = pending.at(index).first;
                const InstanceViewTargetBinding& binding   = pending.at(index).second;
                Scene*                           viewScene = binding.world ? binding.world : binding.view->getScene();

                ViewSettings settings;
                settings.projection  = binding.view->getProjectionType();
                settings.viewport    = {binding.width, binding.height};
                settings.aspectRatio = static_cast<float>(binding.width) / static_cast<float>(binding.height);
                settings.fieldOfView = binding.view->getFieldOfView();
                settings.nearClip    = binding.view->getNearClip();
                settings.farClip     = binding.view->getFarClip();

                ViewFrustum frustum;
                frustum.update(binding.view, settings);

                Renderer::ViewTargetCommand& draw = built.at(index);
                draw.name                         = name;
                draw.width                        = binding.width;
                draw.height                       = binding.height;
                binding.view->onResize({binding.width, binding.height});
                draw.command.camera = previewView(*binding.view, binding.width, binding.height);

                if (viewScene == inScene.get())
                {
                    draw.command.lights    = command.lights;
                    draw.command.sky       = command.sky;
                    draw.command.particles = command.particles;
                    draw.command.polys     = command.polys;
                }
                else if (viewScene)
                {
                    for (CLight* light : viewScene->getActiveComponents<CLight>())
                    {
                        if (light)
                        {
                            draw.command.lights.push_back(light->getLight());
                        }
                    }

                    for (ASky* sky : viewScene->getActors<ASky>())
                    {
                        const Box::Sky* asset = sky->getSky();
                        if (!asset)
                        {
                            continue;
                        }

                        Renderer::DrawSkyData data;
                        data.reference  = asset->getFilepath();
                        data.model      = resolveModelDrawId(m_systems.box, asset->getModel());
                        data.kind       = asset->getKind() == Box::SkyKind::Panorama ? Renderer::DrawSkyKind::Panorama
                                                                                     : Renderer::DrawSkyKind::Cube;
                        data.exposure   = sky->getExposure();
                        data.bIsVisible = sky->isVisible();

                        for (const Box::AssetReference& texture : asset->getTextures())
                        {
                            data.textures.push_back(texture.getReference());
                        }

                        draw.command.sky = data;
                    }
                }

                const std::vector<CMesh*> meshes =
                    viewScene ? viewScene->getActiveComponents<CMesh>() : std::vector<CMesh*>{};
                gatherViewTargetMeshes(meshes, binding.view, frustum, draw.command.meshes);
            }
        );

        views.reserve(built.size());
        for (Renderer::ViewTargetCommand& draw : built)
        {
            views.push_back(std::move(draw));
        }

        m_scene.readIndex.store(index, std::memory_order_release);
        m_scene.writeIndex.store(
            nextSceneWriteIndex(
                index,
                m_scene.busyIndex.load(std::memory_order_acquire),
                m_scene.commandBuffers.size()
            ),
            std::memory_order_relaxed
        );
    }

    void Instance::setViewTarget(const String& inName, CView* inView, Scene* inWorld)
    {
        if (inName.isEmpty() || inName.equals(Renderer::SCREEN_TARGET_ID))
        {
            return;
        }

        const std::shared_ptr<const InstanceViewTargetMap> current = std::atomic_load(&m_grid.viewTargets);
        InstanceViewTargetMap                              next    = *current;
        if (!inView)
        {
            next.erase(inName);
        }
        else
        {
            next[inName].view  = inView;
            next[inName].world = inWorld;
        }

        std::atomic_store(&m_grid.viewTargets, std::make_shared<const InstanceViewTargetMap>(std::move(next)));
    }

    CView* Instance::getViewTargetView(const String& inName) const
    {
        if (inName.isEmpty())
        {
            return nullptr;
        }

        const std::shared_ptr<const InstanceViewTargetMap> targets = std::atomic_load(&m_grid.viewTargets);
        const auto                                         found   = targets->find(inName);
        if (found == targets->end())
        {
            return nullptr;
        }

        return found->second.view;
    }

    void Instance::pushTrace(const SceneTraceRequest& inRequest)
    {
        pushTrace(inRequest, Renderer::Debug::TRACE_COLOR);
    }

    void Instance::pushTrace(const SceneTraceRequest& inRequest, const Vec4& inColor)
    {
        if (!inRequest.isValid() || !hasRenderer())
        {
            return;
        }

        Vertex::List vertices;
        appendTrace(vertices, inRequest, inColor);

        Renderer::Debug::push(vertices, inRequest.duration);
    }

    void Instance::initUI()
    {
        watchView([&](std::shared_ptr<Grid::View> inView) { importViewAssets(inView); });

        m_grid.thread = std::thread(&Instance::tickUI, this);
    }

    void Instance::shutdownUI()
    {
        if (m_grid.thread.joinable())
        {
            m_grid.thread.join();
        }
    }

    void Instance::tickUI()
    {
        bindOwner();
        applyTracerThread("UI");

        Time::Point lastTick = Time::Clock::now();

        while (m_bIsRunning)
        {
            m_systems.box.pump();
            m_systems.box.pumpPreview();

            std::shared_ptr<Grid::View> view = getView();
            if (!view)
            {
                lastTick = Time::Clock::now();
                std::this_thread::yield();

                continue;
            }

            const Time::Point now   = Time::Clock::now();
            const float       delta = std::min(Time::sMiliseconds(now - lastTick), 100.0f);
            lastTick                = now;

            CH_TRACER_SCOPE_SLICE("UI", "Loop", "Tick");

            m_telemetry.ui.start();

            try
            {
                const bool bAdvanceTicks = !isState(InstanceSystem::UI, InstanceState::Paused);
                if (view)
                {
                    view->setAdvanceTicks(bAdvanceTicks);
                    {
                        CH_TRACER_SCOPE_SLICE("UI", "Loop", "Events");
                        view->pumpEvents();
                    }
                    {
                        CH_TRACER_SCOPE_SLICE("UI", "Loop", "Size");
                        view->setSize(m_window.window ? m_window.window->getSize() : getRendererResolution());
                    }
                    view->tick(bAdvanceTicks ? delta : 0.0f);
                    {
                        CH_TRACER_SCOPE_SLICE("UI", "Loop", "Screen");
                        snapshotScreenViewport(view);
                    }
                    buildUICommands(view, m_grid.commandBuffers, m_grid.drawables, m_grid.writeIndex, m_grid.readIndex);
                }

                {
                    CH_TRACER_SCOPE_SLICE("UI", "Loop", "Targets");
                    snapshotViewTargets();
                }
            }
            catch (const std::exception& exception)
            {
                Log::error(exception.what());
            }
            catch (...)
            {
                Log::error("Unhandled UI error");
            }

            m_telemetry.ui.end();

            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    }

    template <typename Visitor>
    static bool visitPaint(Grid::Component* inNode, const Visitor& inVisit)
    {
        if (!inNode)
        {
            return false;
        }

        for (Grid::Component* child : inNode->getPaintChildren())
        {
            if (!child)
            {
                continue;
            }

            if (inVisit(child) || visitPaint(child, inVisit))
            {
                return true;
            }
        }

        return false;
    }

    void Instance::importViewAssets(const std::shared_ptr<Grid::View>& inView)
    {
        if (!inView)
        {
            return;
        }

        for (const Grid::StyleImport& import : inView->getStyleFile().getImports())
        {
            if (import.location.type == Grid::StyleLocationType::URL)
            {
                continue;
            }

            switch (import.type)
            {
            case Grid::StyleImportType::Style:
                inView->importStyleFile(FileSystem::Path(import.location.value));

                break;

            case Grid::StyleImportType::Font:
            case Grid::StyleImportType::Texture:
                m_systems.box.load(FileSystem::Path(import.location.value));

                break;

            default:
                break;
            };
        }
    }

    void Instance::snapshotScreenViewport(const std::shared_ptr<Grid::View>& inView)
    {
        Vec<2, std::uint32_t> size     = {0, 0};
        Vec<2, std::uint32_t> position = {0, 0};

        Grid::Component* viewport = nullptr;
        if (inView)
        {
            if (Grid::Viewport* viewViewport = dynamic_cast<Grid::Viewport*>(inView.get()))
            {
                if (viewViewport->isDisplayable())
                {
                    viewport = viewViewport;
                }
            }

            if (!viewport)
            {
                float            bestArea   = -1.0f;
                float            screenArea = -1.0f;
                Grid::Component* screen     = nullptr;
                visitPaint(
                    inView.get(),
                    [&](Grid::Component* child)
                    {
                        Grid::Viewport* candidate = dynamic_cast<Grid::Viewport*>(child);
                        if (!candidate || !candidate->isDisplayable())
                        {
                            return false;
                        }

                        const Bounds2D bounds = candidate->getDrawBounds();
                        const float    area =
                            std::max(0.0f, bounds.right - bounds.left) * std::max(0.0f, bounds.bottom - bounds.top);
                        const bool bScreen =
                            candidate->target.isEmpty() || candidate->target.equals(Renderer::SCREEN_TARGET_ID);
                        if (bScreen && area > screenArea)
                        {
                            screenArea = area;
                            screen     = candidate;
                        }

                        if (area > bestArea)
                        {
                            bestArea = area;
                            viewport = candidate;
                        }

                        return false;
                    }
                );

                if (screen)
                {
                    viewport = screen;
                }
            }
        }

        if (viewport)
        {
            const Bounds2D bounds = viewport->getDrawBounds();

            size = {
                static_cast<std::uint32_t>(std::max(0.0f, std::round(bounds.right - bounds.left))),
                static_cast<std::uint32_t>(std::max(0.0f, std::round(bounds.bottom - bounds.top)))
            };
            position = {
                static_cast<std::uint32_t>(std::max(0.0f, std::round(bounds.left))),
                static_cast<std::uint32_t>(std::max(0.0f, std::round(bounds.top)))
            };
        }

        m_grid.screenX.store(position.x, std::memory_order_relaxed);
        m_grid.screenY.store(position.y, std::memory_order_relaxed);
        m_grid.screenWidth.store(size.x, std::memory_order_relaxed);
        m_grid.screenHeight.store(size.y, std::memory_order_relaxed);
    }

    void Instance::collectViewportSizes(
        const std::shared_ptr<Grid::View>& inView, std::map<String, std::pair<std::uint32_t, std::uint32_t>>& outSizes
    ) const
    {
        if (!inView)
        {
            return;
        }

        visitPaint(
            inView.get(),
            [&](Grid::Component* child)
            {
                Grid::Viewport* viewport = dynamic_cast<Grid::Viewport*>(child);
                if (!viewport || !viewport->isDisplayable())
                {
                    return false;
                }

                const String& target = viewport->target;
                if (target.isEmpty() || target.equals(Renderer::SCREEN_TARGET_ID))
                {
                    return false;
                }

                const Bounds2D                                bounds = viewport->getDrawBounds();
                const std::pair<std::uint32_t, std::uint32_t> size   = {
                    static_cast<std::uint32_t>(std::max(0.0f, std::round(bounds.right - bounds.left))),
                    static_cast<std::uint32_t>(std::max(0.0f, std::round(bounds.bottom - bounds.top)))
                };
                const auto found = outSizes.find(target);
                if (found == outSizes.end() ||
                    static_cast<std::uint64_t>(size.first) * size.second >
                        static_cast<std::uint64_t>(found->second.first) * found->second.second)
                {
                    outSizes[target] = size;
                }

                return false;
            }
        );
    }

    void Instance::snapshotViewTargets()
    {
        std::map<String, std::pair<std::uint32_t, std::uint32_t>> sizes;
        collectViewportSizes(getView(), sizes);
        applyViewTargetSizes(sizes);
    }

    void Instance::applyViewTargetSizes(const std::map<String, std::pair<std::uint32_t, std::uint32_t>>& inSizes)
    {
        const std::shared_ptr<const InstanceViewTargetMap> current = std::atomic_load(&m_grid.viewTargets);
        InstanceViewTargetMap                              next    = *current;
        for (auto& [name, binding] : next)
        {
            const auto found = inSizes.find(name);
            if (found == inSizes.end())
            {
                continue;
            }

            binding.width  = std::min(found->second.first, Renderer::VIEW_TARGET_EXTENT_MAX);
            binding.height = std::min(found->second.second, Renderer::VIEW_TARGET_EXTENT_MAX);
            if (binding.view && binding.width > 0 && binding.height > 0)
            {
                binding.view->onResize({binding.width, binding.height});
            }
        }

        std::atomic_store(&m_grid.viewTargets, std::make_shared<const InstanceViewTargetMap>(std::move(next)));
    }

    void Instance::buildUICommands(
        std::shared_ptr<Grid::View>               inView,
        std::vector<Renderer::DrawPoly2DCommand>& ioBuffers,
        std::vector<Grid::Component*>&            ioDrawables,
        std::atomic<std::size_t>&                 ioWriteIndex,
        std::atomic<std::size_t>&                 ioReadIndex
    )
    {
        if (!inView || !inView->consumeCommandsDirty() || ioBuffers.empty())
        {
            return;
        }

        CH_TRACER_SCOPE_SLICE("UI", "Commands", "Build");

        const std::size_t index = ioWriteIndex.load(std::memory_order_relaxed);

        Renderer::DrawPoly2DCommand& command = ioBuffers.at(index);
        command.clear();

        const Vec2& viewSize = inView->getSize();

        {
            CH_TRACER_SCOPE_SLICE("UI", "Commands", "Collect");
            inView->collectDrawables(ioDrawables);
        }

        {
            CH_TRACER_SCOPE_SLICE("UI", "Commands", "Fills");
            for (Grid::Component* component : ioDrawables)
            {
                const Bounds2D& clip = component->getOverflowClip();
                Bounds2D        draw = component->getDrawBounds();
                const float     blur = component->getFilterBlur();

                if (blur > 0.0f)
                {
                    const float halo = blur * 3.0f;

                    draw.left -= halo;
                    draw.top -= halo;
                    draw.right += halo;
                    draw.bottom += halo;
                }

                if (clip.isEmpty() || !draw.overlaps(clip))
                {
                    continue;
                }

                const Grid::Primitive& primitive    = component->getPrimitive();
                const Grid::Style&     style        = component->getStyle();
                const Vec2             size         = component->getSize();
                const Mat3             paint        = component->getPaintMatrix();
                const Vec2             visualCenter = component->getVisualCenter();
                const Vec3             mapped       = paint * Vec3(visualCenter.x, visualCenter.y, 1.0f);

                Renderer::DrawPoly2DCommandFill subcommand;
                subcommand.polygon         = primitive.reference;
                subcommand.vertices        = primitive.getSharedVertices();
                subcommand.indices         = primitive.getSharedIndices();
                subcommand.instance.view   = viewSize;
                subcommand.instance.scale  = component->getScale();
                subcommand.instance.size   = size;
                subcommand.instance.offset = Vec2::sZero();
                subcommand.instance
                    .position = {mapped.x - (size.x * 0.5f), mapped.y - (size.y * 0.5f), component->getDepth()};
                subcommand.instance.transformX = {paint[0][0], paint[0][1]};
                subcommand.instance.transformY = {paint[1][0], paint[1][1]};
                subcommand.instance.clip       = {clip.left, clip.top, clip.right, clip.bottom};
                component->getPaintRadius(subcommand.instance.radiusX, subcommand.instance.radiusY);
                component->getOverflowRoundClips(
                    subcommand.instance.innerClip,
                    subcommand.instance.innerClipRadiusX,
                    subcommand.instance.innerClipRadiusY,
                    subcommand.instance.outerClip,
                    subcommand.instance.outerClipRadiusX,
                    subcommand.instance.outerClipRadiusY
                );
                const String backgroundImage = style.background.image.getRaw();
                const bool   bImageGradient  = Grid::StyleGradient::sIsDeclaration(backgroundImage);
                const bool   bColorGradient  = Grid::StyleGradient::sIsDeclaration(style.background.color.getRaw());

                subcommand.bHasTexture = !backgroundImage.isEmpty() && !bImageGradient;
                subcommand.texture     = subcommand.bHasTexture ? backgroundImage : Renderer::Draw::InvalidReference;

                subcommand.glyph        = primitive.glyph;
                subcommand.glyphOutline = primitive.getSharedOutline();
                subcommand.glyphMin     = primitive.outlineMin;
                subcommand.glyphMax     = primitive.outlineMax;

                subcommand.instance.dilation     = primitive.dilation;
                subcommand.instance.filterBlur   = blur;
                subcommand.instance.backdropBlur = style.backdrop.blur.get();
                subcommand.instance.color        = style.background.color.get();

                const float opacity = component->getOpacity();

                auto applyGradient = [](Renderer::DrawPoly2DCommandFill& outFill, const Grid::StyleGradient& inGradient)
                {
                    if (!inGradient.isActive())
                    {
                        return;
                    }

                    const std::uint32_t count = static_cast<std::uint32_t>(
                        std::min(inGradient.stops.size(), static_cast<std::size_t>(Grid::StyleGradient::MAX_STOPS))
                    );

                    outFill.instance.gradientType      = static_cast<std::int32_t>(inGradient.type);
                    outFill.instance.gradientStopCount = static_cast<std::int32_t>(count);
                    outFill.instance.gradientAxis      = inGradient.axis;

                    float offsets[Grid::StyleGradient::MAX_STOPS] = {};
                    for (std::uint32_t i = 0; i < count; i++)
                    {
                        outFill.instance.gradientStops[i] = inGradient.stops.at(i).color;
                        offsets[i]                        = inGradient.stops.at(i).offset;
                    }

                    outFill.instance.gradientOffsets0 = Vec4(offsets[0], offsets[1], offsets[2], offsets[3]);
                    outFill.instance.gradientOffsets1 = Vec4(offsets[4], offsets[5], offsets[6], offsets[7]);

                    if (count > 0)
                    {
                        outFill.instance.color = outFill.instance.gradientStops[0];
                    }
                };

                auto applyOpacity = [opacity](Renderer::DrawPoly2DCommandFill& outFill)
                {
                    outFill.instance.color.a = (outFill.bHasTexture ? 255.0f : outFill.instance.color.a) * opacity;

                    if (outFill.instance.gradientStopCount > 0)
                    {
                        for (std::int32_t i = 0; i < outFill.instance.gradientStopCount; i++)
                        {
                            outFill.instance.gradientStops[i].a *= opacity;
                        }
                    }
                };

                auto stripOverlay = [](Renderer::DrawPoly2DCommandFill& outFill)
                {
                    outFill.bHasTexture                = false;
                    outFill.texture                    = Renderer::Draw::InvalidReference;
                    outFill.instance.backdropBlur      = 0.0f;
                    outFill.instance.borderWidth       = Vec4::sZero();
                    outFill.instance.borderColorTop    = Vec4::sZero();
                    outFill.instance.borderColorRight  = Vec4::sZero();
                    outFill.instance.borderColorBottom = Vec4::sZero();
                    outFill.instance.borderColorLeft   = Vec4::sZero();
                };

                subcommand.instance.borderWidth = style.border.paintedWidths();

                auto borderColor = [&](const auto& inProperty) -> Vec4
                {
                    Vec4 result = inProperty.getRaw().isEmpty() ? style.foregroundColor.get() : inProperty.get();
                    result.a *= component->getOpacity();

                    return result;
                };

                subcommand.instance.borderColorTop    = borderColor(style.border.colorTop);
                subcommand.instance.borderColorRight  = borderColor(style.border.colorRight);
                subcommand.instance.borderColorBottom = borderColor(style.border.colorBottom);
                subcommand.instance.borderColorLeft   = borderColor(style.border.colorLeft);

                const Grid::StyleGradient::List&        gradients = style.background.gradients;
                std::vector<const Grid::StyleGradient*> layers;
                layers.reserve(gradients.size());
                for (const Grid::StyleGradient& layer : gradients)
                {
                    if (layer.isActive())
                    {
                        layers.push_back(&layer);
                    }
                }

                const bool bShouldPaintSolid = !bColorGradient && style.background.color.get().a > 0.0f;

                const bool bIsLayersEmpty = static_cast<bool>(layers.empty());

                if (bIsLayersEmpty)
                {
                    applyOpacity(subcommand);
                    command.fills.emplace_back(std::move(subcommand));
                }

                if (!bIsLayersEmpty)
                {
                    if (bShouldPaintSolid)
                    {
                        Renderer::DrawPoly2DCommandFill fill = subcommand;
                        fill.bHasTexture                     = false;
                        fill.texture                         = Renderer::Draw::InvalidReference;
                        fill.instance.gradientType           = 0;
                        fill.instance.gradientStopCount      = 0;
                        stripOverlay(fill);
                        applyOpacity(fill);
                        command.fills.emplace_back(std::move(fill));
                    }

                    for (int i = static_cast<int>(layers.size()) - 1; i >= 0; i--)
                    {
                        Renderer::DrawPoly2DCommandFill fill = subcommand;
                        fill.bHasTexture                     = false;
                        fill.texture                         = Renderer::Draw::InvalidReference;
                        applyGradient(fill, *layers.at(static_cast<std::size_t>(i)));

                        if (i > 0)
                        {
                            stripOverlay(fill);
                        }

                        applyOpacity(fill);
                        command.fills.emplace_back(std::move(fill));
                    }
                }
            }
        }

        {
            CH_TRACER_SCOPE_SLICE("UI", "Commands", "Sort");
            std::stable_sort(
                command.fills.begin(),
                command.fills.end(),
                [](const Renderer::DrawPoly2DCommandFill& inLeft, const Renderer::DrawPoly2DCommandFill& inRight)
                { return inLeft.instance.position.z < inRight.instance.position.z; }
            );
        }

        auto fillBatchKey = [](const Renderer::DrawPoly2DCommandFill& inFill) -> std::uint64_t
        {
            const String& key = !inFill.polygon.isEmpty() ? inFill.polygon : inFill.glyph;
            if (key.isEmpty())
            {
                return 0;
            }

            return static_cast<std::uint64_t>(std::hash<String>{}(key));
        };

        auto fillBoundsOverlap = [](const Renderer::DrawPoly2DCommandFill& inLeft,
                                    const Renderer::DrawPoly2DCommandFill& inRight) -> bool
        {
            const float leftA   = inLeft.instance.position.x;
            const float topA    = inLeft.instance.position.y;
            const float rightA  = leftA + std::max(inLeft.instance.size.x, inLeft.instance.scale.x);
            const float bottomA = topA + std::max(inLeft.instance.size.y, inLeft.instance.scale.y);
            const float leftB   = inRight.instance.position.x;
            const float topB    = inRight.instance.position.y;
            const float rightB  = leftB + std::max(inRight.instance.size.x, inRight.instance.scale.x);
            const float bottomB = topB + std::max(inRight.instance.size.y, inRight.instance.scale.y);

            return leftA < rightB && rightA > leftB && topA < bottomB && bottomA > topB;
        };

        {
            CH_TRACER_SCOPE_SLICE("UI", "Commands", "Batch");

            Renderer::DrawPoly2DCommandFill::List rebuilt;
            rebuilt.reserve(command.fills.size());

            std::unordered_map<std::uint64_t, std::size_t> lastIndex;
            lastIndex.reserve(command.fills.size());

            for (Renderer::DrawPoly2DCommandFill& fill : command.fills)
            {
                const bool          bHasKey = !fill.polygon.isEmpty() || !fill.glyph.isEmpty();
                const std::uint64_t key     = bHasKey ? fillBatchKey(fill) : 0;
                if (!bHasKey)
                {
                    rebuilt.emplace_back(std::move(fill));
                    continue;
                }

                const auto found = lastIndex.find(key);
                if (found == lastIndex.end() || found->second + 1 == rebuilt.size())
                {
                    lastIndex[key] = rebuilt.size();
                    rebuilt.emplace_back(std::move(fill));
                    continue;
                }

                const std::size_t last     = found->second;
                bool              bBlocked = false;
                for (std::size_t k = last + 1; k < rebuilt.size(); k++)
                {
                    if (fillBoundsOverlap(fill, rebuilt.at(k)))
                    {
                        bBlocked = true;
                        break;
                    }
                }

                if (bBlocked)
                {
                    lastIndex[key] = rebuilt.size();
                    rebuilt.emplace_back(std::move(fill));
                    continue;
                }

                rebuilt.insert(rebuilt.begin() + static_cast<std::ptrdiff_t>(last + 1), std::move(fill));
                lastIndex[key] = last + 1;

                for (auto& [otherKey, index] : lastIndex)
                {
                    if (index > last && otherKey != key)
                    {
                        index++;
                    }
                }
            }

            command.fills.swap(rebuilt);
        }

        ioReadIndex.store(index, std::memory_order_release);
        ioWriteIndex.store(1 - index, std::memory_order_relaxed);
    }
}
