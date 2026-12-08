#include "Chicane/Runtime/Instance.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <memory>
#include <typeinfo>
#include <unordered_set>
#include <vector>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset/Header.hpp"
#include "Chicane/Box/Asset/Preview.hpp"
#include "Chicane/Box/Asset/Preview/Upload.hpp"
#include "Chicane/Box/Font.hpp"
#include "Chicane/Box/Mesh.hpp"
#include "Chicane/Box/Model.hpp"
#include "Chicane/Box/Sky.hpp"
#include "Chicane/Box/Texture.hpp"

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
#include "Chicane/Core/Texture/Material.hpp"
#include "Chicane/Core/Time.hpp"

#include "Chicane/Kerb.hpp"
#include "Chicane/Kerb/Engine.hpp"

#include "Chicane/Drift.hpp"

#include "Chicane/Screech.hpp"

#include "Chicane/Smoke.hpp"
#include "Chicane/Smoke/Engine.hpp"
#include "Chicane/Smoke/Particle.hpp"

#include "Chicane/Grid/Component/Viewport.hpp"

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
    std::shared_ptr<std::vector<Renderer::DrawPolyData>> g_pendingPolys =
        std::make_shared<std::vector<Renderer::DrawPolyData>>();
    std::shared_ptr<std::vector<Renderer::DrawTextureData>> g_pendingTextures =
        std::make_shared<std::vector<Renderer::DrawTextureData>>();
    std::shared_ptr<std::vector<Renderer::DrawGlyphData>> g_pendingGlyphs =
        std::make_shared<std::vector<Renderer::DrawGlyphData>>();

    static String resolveModelDrawId(const Box::AssetReference& inReference)
    {
        const Box::Model* model = Box::load<Box::Model>(inReference.getSource());
        if (!model)
        {
            model = Box::Model::sGetDefault();
        }

        if (!model)
        {
            return inReference.getReference();
        }

        return model->getUniqueId(inReference.getReference());
    }

    static String resolveDefaultModelDrawId()
    {
        const Box::Model* model = Box::Model::sGetDefault();
        if (!model)
        {
            return Box::Model::DEFAULT_REFERENCE;
        }

        return model->getUniqueId(Box::Model::DEFAULT_REFERENCE);
    }

    template <typename T>
    static void enqueuePending(std::shared_ptr<std::vector<T>>& ioQueue, const T& inValue)
    {
        std::shared_ptr<std::vector<T>> current = std::atomic_load_explicit(&ioQueue, std::memory_order_acquire);

        while (true)
        {
            std::shared_ptr<std::vector<T>> next = std::make_shared<std::vector<T>>(*current);
            next->push_back(inValue);

            if (std::atomic_compare_exchange_weak_explicit(
                    &ioQueue,
                    &current,
                    next,
                    std::memory_order_release,
                    std::memory_order_acquire
                ))
            {
                return;
            }
        }
    }

    template <typename T>
    static std::shared_ptr<std::vector<T>> drainPending(std::shared_ptr<std::vector<T>>& ioQueue)
    {
        return std::atomic_exchange_explicit(&ioQueue, std::make_shared<std::vector<T>>(), std::memory_order_acq_rel);
    }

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

    static Renderer::Draw::Id resolvePolyId(
        Renderer::Instance* inRenderer, const Renderer::Draw::Reference& inReference
    )
    {
        if (!inRenderer)
        {
            return Renderer::Draw::InvalidId;
        }

        Renderer::Draw::Id id = inRenderer->findPoly(Renderer::DrawPolyType::e3D, inReference);
        if (id > Renderer::Draw::InvalidId)
        {
            return id;
        }

        return inRenderer->findPoly(Renderer::DrawPolyType::e3D, resolveDefaultModelDrawId());
    }

    static Renderer::Draw::Id resolveTextureId(
        Renderer::Instance* inRenderer, const Renderer::Draw::Reference& inReference, bool inUseDefault
    )
    {
        if (!inRenderer)
        {
            return Renderer::Draw::InvalidId;
        }

        if (!inReference.isEmpty())
        {
            const Renderer::Draw::Id id = inRenderer->findTexture(inReference);
            if (id > Renderer::Draw::InvalidId)
            {
                return id;
            }
        }

        if (!inUseDefault)
        {
            return Renderer::Draw::InvalidId;
        }

        return inRenderer->findTexture(Box::Texture::DEFAULT_REFERENCE);
    }

    static bool isEditorOnly(const Object* inObject)
    {
        for (const Object* node = inObject; node != nullptr; node = node->getParent())
        {
            if (node->isTransient())
            {
                return true;
            }
        }

        return false;
    }

    static View previewView(const CView& inView, std::uint32_t inWidth, std::uint32_t inHeight)
    {
        View        view   = inView.getData();
        const float aspect = inHeight > 0 ? static_cast<float>(inWidth) / static_cast<float>(inHeight) : 1.0f;
        view.clip.x        = inView.getNearClip();
        view.clip.y        = inView.getFarClip();

        const bool bProjectionTypeOrthographic =
            static_cast<bool>(inView.getProjectionType() == ViewProjectionType::Orthographic);

        if (bProjectionTypeOrthographic)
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

        if (!bProjectionTypeOrthographic)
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
            if (!mesh || !mesh->isDrawable() || !mesh->isVisibleTo(inView) || isEditorOnly(mesh))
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

    static bool sceneContains(const Scene& inScene, const Component* inComponent)
    {
        if (!inComponent)
        {
            return false;
        }

        for (Component* component : inScene.getComponents())
        {
            if (component == inComponent)
            {
                return true;
            }
        }

        return false;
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

    Instance& Instance::sInstance()
    {
        static Instance instance;

        return instance;
    }

    Instance::Instance()
        : m_telemetry({}),
          m_bIsRunning(false),
          m_controller(nullptr),
          m_controllerObservable({}),
          m_scene(nullptr),
          m_sceneThread({}),
          m_sceneCommandBuffers({}),
          m_viewTargetBuffers({}),
          m_publishedViewTargets(std::make_shared<ViewTargetMap>()),
          m_sceneWriteIndex(0),
          m_sceneReadIndex(1),
          m_sceneBusyIndex(3),
          m_sceneObservable({}),
          m_view(nullptr),
          m_viewThread({}),
          m_viewCommandBuffers({}),
          m_viewDrawables({}),
          m_viewWriteIndex(0),
          m_viewReadIndex(1),
          m_screenViewportX(0),
          m_screenViewportY(0),
          m_screenViewportWidth(0),
          m_screenViewportHeight(0),
          m_viewObservable({}),
          m_window(nullptr),
          m_renderer(nullptr),
          m_featureFlags(0),
          m_rendererWidth(0),
          m_rendererHeight(0)
    {
        m_sceneCommandBuffers.resize(3);
        m_viewTargetBuffers.resize(3);
        m_sceneBusyIndex.store(m_sceneCommandBuffers.size(), std::memory_order_relaxed);
        m_viewCommandBuffers.resize(2);
    }

    void Instance::run(const InstanceCreateInfo& inCreateInfo)
    {
        Tracer::sSetThreadName("Main");

        {
            CH_TRACER_SCOPE_NAMED("Startup");

            initWindow(inCreateInfo.window);
            initRenderer(inCreateInfo.renderer);
            initBox();
            initKerb();
            initDrift();
            initScreech();
            initSmoke();
            initModules(inCreateInfo.modules);

            if (inCreateInfo.onSetup)
            {
                inCreateInfo.onSetup();
            }

            m_bIsRunning.store(true, std::memory_order_seq_cst);
            initScene();
            initUI();
        }

        const std::function<void()> onFrame = inCreateInfo.onFrame;

        while (true)
        {
            Tracer::sMarkFrame();
            CH_TRACER_SCOPE_NAMED("Frame");

            if (!m_window->run())
            {
                break;
            }

            m_telemetry.loop.start();
            {
                if (hasController())
                {
                    CH_TRACER_SCOPE_NAMED("Controller");
                    m_controller->repeat();
                }

                render();

                if (onFrame)
                {
                    CH_TRACER_SCOPE_NAMED("Game");
                    onFrame();
                }

                m_telemetry.renderer.frame.set(m_renderer ? m_renderer->getGpuDelta() : 0.0f);
            }
            m_telemetry.loop.end();
        }

        m_bIsRunning.store(false, std::memory_order_seq_cst);

        CH_TRACER_SCOPE_NAMED("Shutdown");

        shutdownScene();
        shutdownUI();
        shutdownDrift();
        shutdownSmoke();
        shutdownModules();
        shutdownRenderer();

        m_renderer.reset();
        m_window.reset();
    }

    void Instance::render()
    {
        CH_TRACER_SCOPE_NAMED("Render");

        snapshotRendererState();
        uploadPreviewTextures();

        if (!isState(InstanceSystem::Render, InstanceState::Paused))
        {
            renderScene();
            renderUI();
        }

        if (m_renderer)
        {
            m_renderer->render();
        }
    }

    void Instance::uploadPreviewTextures()
    {
        CH_TRACER_SCOPE_NAMED("Preview Upload");

        if (!m_renderer)
        {
            return;
        }

        if (std::shared_ptr<std::vector<Renderer::DrawPolyData>> polys = drainPending(g_pendingPolys))
        {
            for (const Renderer::DrawPolyData& data : *polys)
            {
                m_renderer->loadPoly(Renderer::DrawPolyType::e3D, data);
            }
        }

        if (std::shared_ptr<std::vector<Renderer::DrawTextureData>> textures = drainPending(g_pendingTextures))
        {
            for (const Renderer::DrawTextureData& data : *textures)
            {
                m_renderer->loadTexture(data);
            }
        }

        if (std::shared_ptr<std::vector<Renderer::DrawGlyphData>> glyphs = drainPending(g_pendingGlyphs))
        {
            for (const Renderer::DrawGlyphData& data : *glyphs)
            {
                m_renderer->loadGlyph(data);
            }
        }

        std::vector<Box::PreviewUpload> pending;
        Box::PreviewUpload::sDrain(pending);

        for (const Box::PreviewUpload& upload : pending)
        {
            if (!upload.image)
            {
                continue;
            }

            Renderer::DrawTextureData data;
            data.reference   = upload.reference;
            data.image       = upload.image;
            data.bStreamable = false;

            m_renderer->loadTexture(data);
        }
    }

    void Instance::snapshotRendererState()
    {
        CH_TRACER_SCOPE_NAMED("Renderer Snapshot");

        if (!m_renderer)
        {
            m_featureFlags.store(0, std::memory_order_relaxed);
            m_rendererWidth.store(0, std::memory_order_relaxed);
            m_rendererHeight.store(0, std::memory_order_relaxed);

            return;
        }

        const Vec<2, std::uint32_t> resolution = m_renderer->getResolution();

        m_featureFlags.store(static_cast<std::uint16_t>(m_renderer->getFeature()), std::memory_order_relaxed);
        m_rendererWidth.store(resolution.x, std::memory_order_relaxed);
        m_rendererHeight.store(resolution.y, std::memory_order_relaxed);
    }

    bool Instance::hasSceneFeature(Renderer::RendererFeature inFeature) const
    {
        return (static_cast<Renderer::RendererFeature>(m_featureFlags.load(std::memory_order_relaxed)) & inFeature) ==
               inFeature;
    }

    Vec<2, std::uint32_t> Instance::getRendererResolution() const
    {
        return {m_rendererWidth.load(std::memory_order_relaxed), m_rendererHeight.load(std::memory_order_relaxed)};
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

    bool Instance::hasController()
    {
        return m_controller != nullptr;
    }

    Controller* Instance::getController()
    {
        return m_controller;
    }

    void Instance::setController(Controller* inController)
    {
        if (inController == m_controller)
        {
            return;
        }

        m_controller = inController;

        m_controllerObservable.next(m_controller);
    }

    Instance::ControllerSubscription Instance::watchController(
        ControllerSubscription::NextCallback     inNext,
        ControllerSubscription::ErrorCallback    inError,
        ControllerSubscription::CompleteCallback inComplete
    )
    {
        return m_controllerObservable.subscribe(inNext, inError, inComplete).next(m_controller);
    }

    Instance::SceneSubscription Instance::watchScene(
        SceneSubscription::NextCallback     inNext,
        SceneSubscription::ErrorCallback    inError,
        SceneSubscription::CompleteCallback inComplete
    )
    {
        return m_sceneObservable.subscribe(inNext, inError, inComplete).next(getScene());
    }

    Instance::ViewSubscription Instance::watchView(
        ViewSubscription::NextCallback     inNext,
        ViewSubscription::ErrorCallback    inError,
        ViewSubscription::CompleteCallback inComplete
    )
    {
        return m_viewObservable.subscribe(inNext, inError, inComplete).next(getView());
    }

    bool Instance::hasWindow() const
    {
        return m_window && m_window.get() != nullptr;
    }

    Window* Instance::getWindow() const
    {
        if (!hasWindow())
        {
            return nullptr;
        }

        return m_window.get();
    }

    Vec<2, std::uint32_t> Instance::getScreenViewport() const
    {
        const std::uint32_t width  = m_screenViewportWidth.load(std::memory_order_relaxed);
        const std::uint32_t height = m_screenViewportHeight.load(std::memory_order_relaxed);

        if (width > 0 && height > 0)
        {
            return {width, height};
        }

        return getRendererResolution();
    }

    Bounds2D Instance::getScreenViewportRect() const
    {
        const std::uint32_t width  = m_screenViewportWidth.load(std::memory_order_relaxed);
        const std::uint32_t height = m_screenViewportHeight.load(std::memory_order_relaxed);

        if (width == 0 || height == 0)
        {
            return {};
        }

        const std::uint32_t x = m_screenViewportX.load(std::memory_order_relaxed);
        const std::uint32_t y = m_screenViewportY.load(std::memory_order_relaxed);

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
        return m_renderer && m_renderer.get() != nullptr;
    }

    Renderer::Instance* Instance::getRenderer() const
    {
        if (!hasRenderer())
        {
            return nullptr;
        }

        return m_renderer.get();
    }

    void Instance::setRenderer(WindowBackend inBackend)
    {
        if (!hasWindow())
        {
            return;
        }

        shutdownRenderer();

        m_window->setBackend(inBackend);
    }

    void Instance::initWindow(const WindowSettings& inSettings)
    {
        if (hasWindow())
        {
            return;
        }

        m_window = std::make_unique<Window>();
        m_window->init(inSettings);
        m_window->watchEvent(
            [this](const WindowEvent& inEvent)
            {
                if (std::shared_ptr<Grid::View> view = getView())
                {
                    view->post(inEvent);

                    if (m_window && !m_window->isFocused())
                    {
                        m_window->setCursor(view->getPointer());
                    }
                }
            }
        );
        m_window->watchBackend(
            [this](WindowBackend inValue)
            {
                if (hasRenderer())
                {
                    m_renderer->reloadBackend();
                }
            }
        );
    }

    void Instance::initRenderer(const Renderer::Settings& inSettings)
    {
        if (hasRenderer() || !hasWindow())
        {
            return;
        }

        m_renderer = std::make_unique<Renderer::Instance>();
        m_renderer->init(inSettings);
        m_renderer->setWindow(m_window.get());
        snapshotRendererState();
    }

    void Instance::shutdownRenderer()
    {
        if (!hasRenderer())
        {
            return;
        }

        m_renderer->shutdown();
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

    void Instance::initBox()
    {
        Box::watch(
            [&](const Box::Asset* inAsset)
            {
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

                        enqueuePending(g_pendingPolys, data);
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
                        data.reference   = texture->getFrameId(i);
                        data.image       = texture->getFrame(i).lock();
                        data.mips        = texture->getMipChain(i);
                        data.bStreamable = true;

                        enqueuePending(g_pendingTextures, data);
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

                            enqueuePending(g_pendingGlyphs, data);
                        }
                    }

                    return;
                }
            }
        );

        Box::watchPreview(
            [](const Box::AssetPreview* inPreview)
            {
                if (!inPreview || !inPreview->image)
                {
                    return;
                }

                Box::PreviewUpload::sEnqueue(inPreview->textureId(), inPreview->image);
            }
        );

        Box::load(Box::Font::DEFAULT_SOURCE);
        Box::load(Box::Model::DEFAULT_SOURCE);
        Box::load(Box::Mesh::SPHERE_SOURCE);
        Box::load(Box::Texture::DEFAULT_SOURCE);

        uploadPreviewTextures();
    }

    void Instance::initKerb()
    {
        Kerb::init();
    }

    void Instance::initDrift()
    {
        Drift::init();
    }

    void Instance::shutdownDrift()
    {
        Drift::shutdown();
    }

    void Instance::initScreech()
    {
        Screech::init();
    }

    void Instance::initSmoke()
    {
        Smoke::init();
    }

    void Instance::shutdownSmoke()
    {
        Smoke::shutdown();
    }

    void Instance::initScene()
    {
        m_sceneThread = std::thread(&Instance::tickScene, this);
    }

    void Instance::shutdownScene()
    {
        if (m_sceneThread.joinable())
        {
            m_sceneThread.join();
        }
    }

    void Instance::tickScene()
    {
        Tracer::sSetThreadName("Scene");

        Telemetry telemetry = {};

        while (m_bIsRunning)
        {
            telemetry.start();
            {
                Box::pump();

                std::shared_ptr<Scene> scene = getScene();

                if (!scene)
                {
                    std::this_thread::yield();

                    continue;
                }

                CH_TRACER_SCOPE_NAMED("Scene Loop");

                scene->claim();
                scene->pumpEvents();

                if (!isState(InstanceSystem::Physics, InstanceState::Paused))
                {
                    m_telemetry.physics.start();
                    {
                        Kerb::Engine::sInstance().tick(telemetry.frame.delta * 0.001f);
                    }
                    m_telemetry.physics.end();
                }

                if (!isState(InstanceSystem::Scene, InstanceState::Paused))
                {
                    m_telemetry.animation.start();
                    {
                        Drift::tick(telemetry.frame.delta);
                    }
                    m_telemetry.animation.end();

                    m_telemetry.scene.start();
                    {
                        scene->tick(telemetry.frame.delta);

                        Smoke::tick(telemetry.frame.delta * 0.001f);

                        buildSceneCommands(scene);
                    }
                    m_telemetry.scene.end();
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            }
            telemetry.end();
        }
    }

    void Instance::buildSceneCommands(std::shared_ptr<Scene> inScene)
    {
        if (!inScene)
        {
            return;
        }

        CH_TRACER_SCOPE_NAMED("Scene Commands");

        const std::size_t index = m_sceneWriteIndex.load(std::memory_order_relaxed);

        Renderer::DrawPoly3DCommand& command = m_sceneCommandBuffers.at(index);
        command.clear();

        CCamera*                    activeCamera       = nullptr;
        const Vec<2, std::uint32_t> screenViewport     = getScreenViewport();
        const Vec<2, std::uint32_t> rendererResolution = getRendererResolution();

        for (CCamera* camera : inScene->getActiveComponents<CCamera>())
        {
            camera->onResize(screenViewport);

            command.camera = camera->getData();

            activeCamera = camera;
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
                    if (!object || typeid(*object) != typeid(CMesh))
                    {
                        return;
                    }

                    addCandidateMesh(static_cast<CMesh*>(object));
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

            const bool bAttachedToCamera = activeCamera != nullptr && mesh->isDescendantOf(activeCamera);
            const bool bIsCulled         = !has(mesh->rendering, MeshRendering::Uncullable) && !bAttachedToCamera &&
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

                        const bool bAttachedToCamera = activeCamera != nullptr && mesh->isDescendantOf(activeCamera);
                        const bool bIsCulled = !has(mesh->rendering, MeshRendering::Uncullable) && !bAttachedToCamera &&
                                               activeCamera != nullptr && !activeCamera->canSee(mesh);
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
            data.reference = asset->getFilepath();
            data.model     = resolveModelDrawId(asset->getModel());
            data.kind      = asset->getKind() == Box::SkyKind::Panorama ? Renderer::DrawSkyKind::Panorama
                                                                        : Renderer::DrawSkyKind::Cube;
            data.exposure  = sky->getExposure();
            data.bVisible  = sky->isVisible();

            for (const Box::AssetReference& texture : asset->getTextures())
            {
                data.textures.push_back(texture.getReference());
            }

            command.sky = data;
        }

        for (const Smoke::Particle& particle : Smoke::Engine::sInstance().getParticles())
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

                const Box::Model* model = Box::load<Box::Model>(asset->getModel().getSource());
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
            const std::shared_ptr<const ViewTargetMap> targets = std::atomic_load(&m_publishedViewTargets);
            requests.reserve(targets->size());
            for (const auto& [name, binding] : *targets)
            {
                requests.emplace_back(name, binding);
            }
        }

        std::vector<Renderer::ViewTargetCommand>& views = m_viewTargetBuffers.at(index);
        views.clear();

        std::vector<std::pair<String, InstanceViewTargetBinding>> pending;
        pending.reserve(requests.size());
        for (const auto& [name, binding] : requests)
        {
            if (!binding.view || binding.view->isTransient() || !sceneContains(*inScene, binding.view))
            {
                continue;
            }

            if (name.equals(Renderer::SCREEN_TARGET_ID) || binding.width == 0 || binding.height == 0)
            {
                continue;
            }

            pending.emplace_back(name, binding);
        }

        const std::vector<CMesh*> meshes =
            pending.empty() ? std::vector<CMesh*>{} : inScene->getActiveComponents<CMesh>();
        std::vector<Renderer::ViewTargetCommand> built(pending.size());
        WorkerPool::sParallel(
            pending.size(),
            [&pending, &meshes, &command, &built](std::size_t index)
            {
                const String&                    name    = pending.at(index).first;
                const InstanceViewTargetBinding& binding = pending.at(index).second;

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
                draw.command.camera               = previewView(*binding.view, binding.width, binding.height);
                draw.command.lights               = command.lights;
                draw.command.sky                  = command.sky;
                draw.command.particles            = command.particles;

                gatherViewTargetMeshes(meshes, binding.view, frustum, draw.command.meshes);
            }
        );

        views.reserve(built.size());
        for (Renderer::ViewTargetCommand& draw : built)
        {
            views.push_back(std::move(draw));
        }

        m_sceneReadIndex.store(index, std::memory_order_release);
        m_sceneWriteIndex.store(
            nextSceneWriteIndex(index, m_sceneBusyIndex.load(std::memory_order_acquire), m_sceneCommandBuffers.size()),
            std::memory_order_relaxed
        );
    }

    void Instance::renderScene()
    {
        CH_TRACER_SCOPE_NAMED("Scene Submit");

        const std::size_t index = m_sceneReadIndex.load(std::memory_order_acquire);
        m_sceneBusyIndex.store(index, std::memory_order_release);

        const Renderer::DrawPoly3DCommand              command = m_sceneCommandBuffers.at(index);
        const std::vector<Renderer::ViewTargetCommand> views   = m_viewTargetBuffers.at(index);

        m_sceneBusyIndex.store(m_sceneCommandBuffers.size(), std::memory_order_release);

        m_renderer->useCamera(command.camera);
        m_renderer->addLight(command.lights);
        m_renderer->loadSky(command.sky);
        publishViewTargets(views);

        for (const Renderer::DrawParticle& particle : command.particles)
        {
            m_renderer->drawParticle(particle);
        }

        for (const Renderer::DrawPoly3DCommandMesh& mesh : command.meshes)
        {
            Renderer::DrawPoly3DInstance instance = mesh.instance;
            if (!m_renderer->hasFeature(Renderer::RendererFeature::Light))
            {
                instance.flags &= ~Renderer::DrawPoly3DFlag::Lit;
            }
            for (std::uint8_t slot = 0; slot < TEXTURE_MATERIAL_COUNT; slot++)
            {
                instance.textures[slot] = resolveTextureId(
                    m_renderer.get(),
                    mesh.textures[slot],
                    slot == static_cast<std::uint8_t>(TextureMaterial::Albedo)
                );
            }

            m_renderer->drawPoly(resolvePolyId(m_renderer.get(), mesh.model), instance);
        }

        for (const Renderer::DrawPoly3DCommandPoly& poly : command.polys)
        {
            m_renderer->drawPoly(m_renderer->loadPoly(Renderer::DrawPolyType::e3D, poly.data), poly.instance);
        }

        if (!m_renderer->hasFeature(Renderer::RendererFeature::Traces))
        {
            return;
        }

        Vertex::List traces = Renderer::Debug::getVertices();
        if (traces.empty())
        {
            return;
        }

        const Renderer::DrawPoly3DCommandPoly poly = makeLinePoly(std::move(traces));
        m_renderer->drawPoly(m_renderer->loadPoly(Renderer::DrawPolyType::e3D, poly.data), poly.instance);
    }

    void Instance::publishViewTargets(const std::vector<Renderer::ViewTargetCommand>& inCommands)
    {
        CH_TRACER_SCOPE_NAMED("View Targets");

        if (!m_renderer)
        {
            return;
        }

        m_renderer->clearViewTargets();
        for (const Renderer::ViewTargetCommand& draw : inCommands)
        {
            if (draw.width == 0 || draw.height == 0)
            {
                continue;
            }

            m_renderer->useViewTarget(draw.name);

            Renderer::Frame frame;
            frame.useCamera(draw.command.camera);
            frame.addLight(draw.command.lights);
            frame.drawParticles(draw.command.particles);

            for (const Renderer::DrawPoly3DCommandMesh& mesh : draw.command.meshes)
            {
                Renderer::DrawPoly3DInstance instance = mesh.instance;
                if (!m_renderer->hasFeature(Renderer::RendererFeature::Light))
                {
                    instance.flags &= ~Renderer::DrawPoly3DFlag::Lit;
                }
                for (std::uint8_t slot = 0; slot < TEXTURE_MATERIAL_COUNT; slot++)
                {
                    instance.textures[slot] = resolveTextureId(
                        m_renderer.get(),
                        mesh.textures[slot],
                        slot == static_cast<std::uint8_t>(TextureMaterial::Albedo)
                    );
                }

                frame.draw(resolvePolyId(m_renderer.get(), mesh.model), instance);
            }

            m_renderer->setViewTarget(draw.name, std::move(frame), draw.width, draw.height);
        }
    }

    void Instance::setViewTarget(const String& inName, CView* inView)
    {
        if (inName.isEmpty() || inName.equals(Renderer::SCREEN_TARGET_ID))
        {
            return;
        }

        const std::shared_ptr<const ViewTargetMap> current = std::atomic_load(&m_publishedViewTargets);
        ViewTargetMap                              next    = *current;
        if (!inView)
        {
            next.erase(inName);
        }
        else
        {
            next[inName].view = inView;
        }

        std::atomic_store(&m_publishedViewTargets, std::make_shared<const ViewTargetMap>(std::move(next)));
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
        watchView(
            [&](std::shared_ptr<Grid::View> inView)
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
                        Box::load(FileSystem::Path(import.location.value));

                        break;

                    default:
                        break;
                    };
                }
            }
        );

        m_viewThread = std::thread(&Instance::tickUI, this);
    }

    void Instance::shutdownUI()
    {
        if (m_viewThread.joinable())
        {
            m_viewThread.join();
        }
    }

    void Instance::tickUI()
    {
        Tracer::sSetThreadName("UI");

        Time::Point lastTick = Time::Clock::now();

        while (m_bIsRunning)
        {
            Box::pump();
            Box::pumpPreview();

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

            if (!isState(InstanceSystem::UI, InstanceState::Paused))
            {
                CH_TRACER_SCOPE_NAMED("UI Loop");

                m_telemetry.ui.start();

                view->pumpEvents();

                view->setSize(getRendererResolution());

                view->tick(delta);

                snapshotScreenViewport(view);
                snapshotViewTargets(view);

                buildUICommands(view);

                m_telemetry.ui.end();
            }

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
                visitPaint(
                    inView.get(),
                    [&](Grid::Component* child)
                    {
                        Grid::Viewport* candidate = dynamic_cast<Grid::Viewport*>(child);
                        if (!candidate || !candidate->isDisplayable())
                        {
                            return false;
                        }

                        if (!candidate->target.isEmpty() && !candidate->target.equals(Grid::Viewport::DEFAULT_TARGET))
                        {
                            return false;
                        }

                        viewport = candidate;

                        return true;
                    }
                );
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

        m_screenViewportX.store(position.x, std::memory_order_relaxed);
        m_screenViewportY.store(position.y, std::memory_order_relaxed);
        m_screenViewportWidth.store(size.x, std::memory_order_relaxed);
        m_screenViewportHeight.store(size.y, std::memory_order_relaxed);
    }

    void Instance::snapshotViewTargets(const std::shared_ptr<Grid::View>& inView)
    {
        std::map<String, std::pair<std::uint32_t, std::uint32_t>> sizes;
        if (inView)
        {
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
                    if (target.isEmpty() || target.equals(Renderer::SCREEN_TARGET_ID) ||
                        sizes.find(target) != sizes.end())
                    {
                        return false;
                    }

                    const Bounds2D bounds = viewport->getDrawBounds();
                    sizes.emplace(
                        target,
                        std::pair<std::uint32_t, std::uint32_t>{
                            static_cast<std::uint32_t>(std::max(0.0f, std::round(bounds.right - bounds.left))),
                            static_cast<std::uint32_t>(std::max(0.0f, std::round(bounds.bottom - bounds.top)))
                        }
                    );

                    return false;
                }
            );
        }

        const std::shared_ptr<const ViewTargetMap> current = std::atomic_load(&m_publishedViewTargets);
        ViewTargetMap                              next    = *current;
        for (auto& [name, binding] : next)
        {
            const std::map<String, std::pair<unsigned int, unsigned int>>::iterator found = sizes.find(name);
            if (found == sizes.end())
            {
                binding.width  = 0;
                binding.height = 0;

                continue;
            }

            binding.width  = std::min(found->second.first, Renderer::VIEW_TARGET_EXTENT_MAX);
            binding.height = std::min(found->second.second, Renderer::VIEW_TARGET_EXTENT_MAX);
        }

        std::atomic_store(&m_publishedViewTargets, std::make_shared<const ViewTargetMap>(std::move(next)));
    }

    void Instance::buildUICommands(std::shared_ptr<Grid::View> inView)
    {
        if (!inView || !inView->consumeCommandsDirty())
        {
            return;
        }

        CH_TRACER_SCOPE_NAMED("UI Commands");

        std::size_t index = m_viewWriteIndex.load(std::memory_order_relaxed);

        Renderer::DrawPoly2DCommand& command = m_viewCommandBuffers.at(index);
        command.clear();

        const Vec2& viewSize = inView->getSize();

        inView->collectDrawables(m_viewDrawables);

        for (Grid::Component* component : m_viewDrawables)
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

            const bool bPaintSolid = !bColorGradient && style.background.color.get().a > 0.0f;

            const bool bLayersEmpty = static_cast<bool>(layers.empty());

            if (bLayersEmpty)
            {
                applyOpacity(subcommand);
                command.fills.emplace_back(std::move(subcommand));
            }

            if (!bLayersEmpty)
            {
                if (bPaintSolid)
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

        // Sort draw order by z-index
        std::stable_sort(
            command.fills.begin(),
            command.fills.end(),
            [](const Renderer::DrawPoly2DCommandFill& inLeft, const Renderer::DrawPoly2DCommandFill& inRight)
            { return inLeft.instance.position.z < inRight.instance.position.z; }
        );

        m_viewReadIndex.store(index, std::memory_order_release);
        m_viewWriteIndex.store(1 - index, std::memory_order_relaxed);
    }

    void Instance::renderUI()
    {
        CH_TRACER_SCOPE_NAMED("UI Submit");

        if (!hasRenderer())
        {
            return;
        }

        const std::size_t index = m_viewReadIndex.load(std::memory_order_acquire);

        const Renderer::DrawPoly2DCommand& command = m_viewCommandBuffers.at(index);

        for (const Renderer::DrawPoly2DCommandFill& fill : command.fills)
        {
            Renderer::DrawPoly2DInstance instance = fill.instance;

            if (fill.bHasTexture)
            {
                instance.texture = m_renderer->findTexture(fill.texture);

                if (instance.texture <= Renderer::Draw::InvalidId)
                {
                    instance.texture = m_renderer->findTexture(Box::Texture::DEFAULT_REFERENCE);
                }
            }

            instance.glyph = m_renderer->findGlyph(fill.glyph);

            if (instance.glyph <= Renderer::Draw::InvalidId && fill.glyphOutline && !fill.glyphOutline->empty())
            {
                Renderer::DrawGlyphData data;
                data.reference = fill.glyph;
                data.boundsMin = fill.glyphMin;
                data.boundsMax = fill.glyphMax;
                data.points    = *fill.glyphOutline;

                instance.glyph = m_renderer->loadGlyph(data);
            }

            Renderer::Draw::Id polygon = m_renderer->findPoly(Renderer::DrawPolyType::e2D, fill.polygon);

            if (polygon <= Renderer::Draw::InvalidId)
            {
                Renderer::DrawPolyData data;
                data.reference = fill.polygon;

                if (fill.vertices)
                {
                    data.vertices = *fill.vertices;
                }

                if (fill.indices)
                {
                    data.indices = *fill.indices;
                }

                polygon = m_renderer->loadPoly(Renderer::DrawPolyType::e2D, data);
            }

            m_renderer->drawPoly(polygon, instance);
        }
    }
}
