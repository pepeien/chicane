#include "Chicane/Renderer/Instance.hpp"

#include <algorithm>
#include <atomic>
#include <memory>
#include <vector>

#include "Chicane/Core/Image.hpp"
#include "Chicane/Core/Math/Vertex.hpp"
#include "Chicane/Core/Texture/Material.hpp"
#include "Chicane/Core/Tracer.hpp"
#include "Chicane/Renderer/Debug.hpp"
#include "Chicane/Renderer/Draw.hpp"
#include "Chicane/Renderer/Draw/Glyph/Data.hpp"
#include "Chicane/Renderer/Draw/Particle.hpp"
#include "Chicane/Renderer/Draw/Poly/2D/Command.hpp"
#include "Chicane/Renderer/Draw/Poly/2D/Command/Fill.hpp"
#include "Chicane/Renderer/Draw/Poly/2D/Instance.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Command.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Command/Mesh.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Command/Poly.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Flag.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Instance.hpp"
#include "Chicane/Renderer/Draw/Poly/Data.hpp"
#include "Chicane/Renderer/Draw/Poly/Mode.hpp"
#include "Chicane/Renderer/Draw/Poly/Topology.hpp"
#include "Chicane/Renderer/Draw/Poly/Type.hpp"
#include "Chicane/Renderer/Frame.hpp"
#include "Chicane/Renderer/Frame/Submit.hpp"
#include "Chicane/Renderer/Resource.hpp"
#include "Chicane/Renderer/View/Target.hpp"

#if CHICANE_OPENGL
    #include "Backend/OpenGL.hpp"
#endif

#if CHICANE_VULKAN
    #include "Backend/Vulkan.hpp"
#endif

namespace Chicane
{
    namespace Renderer
    {
        Instance::Instance()
            : m_window(nullptr),
              m_overlayWindow(nullptr),
              m_overlayFrame({}),
              m_settings({}),
              m_frames({}),
              m_currentFrame(0U),
              m_viewTargets({}),
              m_polyResources({}),
              m_textureResources({}),
              m_skyResource({}),
              m_fallbackPoly(Draw::InvalidReference),
              m_fallbackTexture(Draw::InvalidReference),
              m_features(static_cast<std::uint16_t>(RendererFeature::Default)),
              m_backend(nullptr)
        {}

        void Instance::init(const Settings& inSettings)
        {
            m_settings = inSettings;

            setFramesInFlight(m_settings.framesInFlight);
        }

        void Instance::shutdown()
        {
            if (hasBackend())
            {
                m_backend->onShutdown();
            }
        }

        std::unique_ptr<Image> Instance::captureScreen()
        {
            if (!hasBackend())
            {
                return nullptr;
            }

            std::uint32_t              width  = 0;
            std::uint32_t              height = 0;
            std::vector<unsigned char> rgba;
            if (!m_backend->captureScreen(width, height, rgba) || width == 0 || height == 0 || rgba.empty())
            {
                return nullptr;
            }

            return std::make_unique<Image>(rgba.data(), static_cast<int>(width), static_cast<int>(height), 4, 4);
        }

        void Instance::render(const FrameSubmit& inSubmit)
        {
            uploadQueued();

            if (inSubmit.scene)
            {
                const std::vector<ViewTargetCommand> emptyViews;
                submitScene(*inSubmit.scene, inSubmit.views ? *inSubmit.views : emptyViews);
            }

            if (inSubmit.ui)
            {
                submitUI(*inSubmit.ui);
            }

            if (inSubmit.overlayUi)
            {
                submitOverlayUI(*inSubmit.overlayUi);
            }

            present();
        }

        void Instance::queuePoly(const DrawPolyData& inData)
        {
            m_pendingPolys.push(inData);
        }

        void Instance::queueTexture(const DrawTextureData& inData)
        {
            m_pendingTextures.push(inData);
        }

        void Instance::queueGlyph(const DrawGlyphData& inData)
        {
            m_pendingGlyphs.push(inData);
        }

        void Instance::uploadQueued()
        {
            CH_TRACER_SCOPE_NAMED("Preview Upload");

            for (const DrawPolyData& data : m_pendingPolys.drain())
            {
                loadPoly(DrawPolyType::e3D, data);
            }

            for (const DrawTextureData& data : m_pendingTextures.drain())
            {
                loadTexture(data);
            }

            for (const DrawGlyphData& data : m_pendingGlyphs.drain())
            {
                loadGlyph(data);
            }
        }

        void Instance::setFallbackPoly(const Draw::Reference& inReference)
        {
            m_fallbackPoly = inReference;
        }

        void Instance::setFallbackTexture(const Draw::Reference& inReference)
        {
            m_fallbackTexture = inReference;
        }

        void Instance::present()
        {
            if (!hasBackend())
            {
                return;
            }

            CH_TRACER_SCOPE_NAMED("Renderer");

            syncDirtyResources();

            Frame& currentFrame = getCurrentFrame();
            currentFrame.setFeature(getFeature());
            currentFrame.setup(m_polyResources);
            currentFrame.setup(m_skyResource);

            {
                CH_TRACER_SCOPE_NAMED("Texture Stream");

                m_textureStreamer.tick(
                    currentFrame,
                    m_textureResources,
                    m_backend->getResourceBudget(Resource::Texture),
                    getResolution().y
                );
            }

            if (m_textureResources.isDirty())
            {
                m_backend->onLoad(m_textureResources);
                m_textureResources.markAsClean();
            }

            for (InstanceViewTarget& target : m_viewTargets)
            {
                target.frame.setFeature(getFeature());
                target.frame.setup(m_polyResources);
                target.frame.setup(m_skyResource);
            }

            {
                CH_TRACER_SCOPE_NAMED("Draw");

                m_backend->onBeginRender();
                m_backend->onRender(currentFrame);
                if (m_overlayWindow)
                {
                    m_overlayFrame.setFeature(getFeature());
                    m_overlayFrame.setup(m_polyResources);
                    m_overlayFrame.setup(m_skyResource);
                    m_backend->onRenderOverlay(m_overlayFrame);
                    m_overlayFrame.reset();
                }
                m_backend->onEndRender();
            }

            currentFrame.reset();
            for (InstanceViewTarget& target : m_viewTargets)
            {
                target.frame.reset();
            }
            m_viewTargets.clear();
            resetResources();
            Debug::prune(true);

            m_currentFrame = (m_currentFrame + 1) % m_frames.size();
        }

        void Instance::useCamera(const View& inData)
        {
            getCurrentFrame().useCamera(inData);
        }

        void Instance::useViewTarget(const String& inName)
        {
            if (!m_backend || inName.isEmpty() || inName.equals(SCREEN_TARGET_ID))
            {
                return;
            }

            m_backend->registerViewTarget(inName);
            if (findTexture(inName) > Draw::InvalidId)
            {
                return;
            }

            DrawTextureData data;
            data.reference   = inName;
            data.bIsStreamable = false;
            loadTexture(data);
        }

        void Instance::setViewTarget(const String& inName, Frame inFrame, std::uint32_t inWidth, std::uint32_t inHeight)
        {
            if (inName.isEmpty() || inName.equals(SCREEN_TARGET_ID) || inWidth == 0 || inHeight == 0)
            {
                return;
            }

            for (InstanceViewTarget& target : m_viewTargets)
            {
                if (!target.name.equals(inName))
                {
                    continue;
                }

                target.frame  = std::move(inFrame);
                target.width  = inWidth;
                target.height = inHeight;

                return;
            }

            InstanceViewTarget target;
            target.name   = inName;
            target.frame  = std::move(inFrame);
            target.width  = inWidth;
            target.height = inHeight;
            m_viewTargets.push_back(std::move(target));
        }

        void Instance::clearViewTargets()
        {
            m_viewTargets.clear();
        }

        const std::vector<InstanceViewTarget>& Instance::getViewTargets() const
        {
            return m_viewTargets;
        }

        void Instance::addLight(const Light::List& inData)
        {
            getCurrentFrame().addLight(inData);
        }

        void Instance::addLight(const Light& inData)
        {
            getCurrentFrame().addLight(inData);
        }

        Frame& Instance::getCurrentFrame()
        {
            return m_frames.at(m_currentFrame);
        }

        const Frame& Instance::getCurrentFrame() const
        {
            return m_frames.at(m_currentFrame);
        }

        Draw::Id Instance::findPoly(DrawPolyType inType, const Draw::Reference& inReference)
        {
            return getPolyResource(inType).findId(inReference);
        }

        Draw::Id Instance::loadPoly(DrawPolyType inType, const DrawPolyData& inData)
        {
            return getPolyResource(inType).add(inType, inData);
        }

        Draw::Id Instance::findGlyph(const Draw::Reference& inReference)
        {
            return getPolyResource(DrawPolyType::e2D).findGlyph(inReference);
        }

        Draw::Id Instance::loadGlyph(const DrawGlyphData& inData)
        {
            return getPolyResource(DrawPolyType::e2D).addGlyph(inData);
        }

        Draw::Id Instance::findTexture(const Draw::Reference& inReference)
        {
            return m_textureResources.findId(inReference);
        }

        Draw::Id Instance::loadTexture(const DrawTextureData& inData)
        {
            return m_textureResources.add(inData);
        }

        Draw::Id Instance::findTarget(const Draw::Reference& inReference)
        {
            return findTexture(inReference);
        }

        Draw::Id Instance::findSky(const Draw::Reference& inReference)
        {
            return m_skyResource.findId(inReference);
        }

        static bool hasSkySample(const Image::Instance& inImage)
        {
            return inImage && inImage->getWidth() > 0 && inImage->getHeight() > 0 &&
                   (inImage->getPixels() != nullptr || inImage->getFloatPixels() != nullptr);
        }

        Draw::Id Instance::loadSky(const DrawSkyData& inData)
        {
            if (inData.reference.isEmpty())
            {
                m_skyResource.clear();

                return Draw::InvalidId;
            }

            m_skyResource.exposure = inData.exposure;
            m_skyResource.bIsVisible = inData.bIsVisible;

            DrawSky sky;
            sky.reference = inData.reference;
            sky.kind      = inData.kind;

            for (const Draw::Reference& texture : inData.textures)
            {
                const DrawTexture& draw = m_textureResources.getDraw(texture);
                if (!hasSkySample(draw.getSampleImage()))
                {
                    return Draw::InvalidId;
                }

                sky.textures.push_back(draw);
            }

            sky.model = getPolyResource(DrawPolyType::e3D).getDraw(inData.model);

            if (sky.model.id <= Draw::InvalidId)
            {
                return Draw::InvalidId;
            }

            const Draw::Id existing = findSky(inData.reference);
            if (existing != Draw::InvalidId)
            {
                const DrawSky& current = m_skyResource.getDraw();
                bool           bIsSame   = current.kind == sky.kind && current.model.id == sky.model.id &&
                             current.textures.size() == sky.textures.size();
                if (bIsSame)
                {
                    for (std::size_t index = 0; index < current.textures.size(); index++)
                    {
                        if (!current.textures[index].reference.equals(sky.textures[index].reference) ||
                            current.textures[index].width != sky.textures[index].width ||
                            current.textures[index].height != sky.textures[index].height)
                        {
                            bIsSame = false;

                            break;
                        }
                    }
                }

                if (bIsSame)
                {
                    return existing;
                }
            }

            m_skyResource.add(sky);

            return m_skyResource.findId(sky.reference);
        }

        void Instance::drawParticle(const DrawParticle& inData)
        {
            getCurrentFrame().drawParticle(inData);
        }

        void Instance::drawParticles(const DrawParticle::List& inData)
        {
            getCurrentFrame().drawParticles(inData);
        }

        void Instance::enableFeature(RendererFeature inFeature)
        {
            m_features.fetch_or(static_cast<std::uint16_t>(inFeature), std::memory_order_relaxed);
        }

        void Instance::disableFeature(RendererFeature inFeature)
        {
            m_features.fetch_and(
                static_cast<std::uint16_t>(~static_cast<std::uint16_t>(inFeature)),
                std::memory_order_relaxed
            );
        }

        void Instance::toggleFeature(RendererFeature inFeature)
        {
            if (hasFeature(inFeature))
            {
                disableFeature(inFeature);

                return;
            }

            enableFeature(inFeature);
        }

        RendererFeature Instance::getFeature() const
        {
            return static_cast<RendererFeature>(m_features.load(std::memory_order_relaxed));
        }

        bool Instance::hasFeature(RendererFeature inFeature) const
        {
            return (getFeature() & inFeature) == inFeature;
        }

        float Instance::getGpuDelta() const
        {
            if (!hasBackend())
            {
                return 0.0f;
            }

            return m_backend->getGpuDelta();
        }

        bool Instance::hasWindow() const
        {
            return m_window != nullptr;
        }

        const Window* Instance::getWindow() const
        {
            return m_window;
        }

        void Instance::setWindow(const Window* inWindow)
        {
            m_window = inWindow;

            reloadBackend();
        }

        const Window* Instance::getOverlayWindow() const
        {
            return m_overlayWindow;
        }

        void Instance::setOverlayWindow(const Window* inWindow)
        {
            m_overlayWindow = inWindow;

            if (hasBackend())
            {
                m_backend->setOverlayWindow(inWindow);
            }
        }

        void Instance::resizeOverlay()
        {
            if (hasBackend())
            {
                m_backend->onResizeOverlay();
            }
        }

        void Instance::removeBackendLayer(const String& inId)
        {
            if (hasBackend())
            {
                m_backend->removeLayer(inId);
            }
        }

        Vec<2, std::uint32_t> Instance::getResolution() const
        {
            if (!hasWindow())
            {
                return m_settings.resolution;
            }

            const Vec<2, std::uint32_t>& windowSize = m_window->getSize();

            return {std::max(m_settings.resolution.x, windowSize.x), std::max(m_settings.resolution.y, windowSize.y)};
        }

        void Instance::setResolution(const Vec<2, std::uint32_t>& inValue)
        {
            m_settings.resolution = inValue;

            if (hasBackend())
            {
                m_backend->onResize();
            }
        }

        std::uint32_t Instance::getFrameInFlighCount() const
        {
            return m_settings.framesInFlight;
        }

        void Instance::setFramesInFlight(std::uint32_t inValue)
        {
            m_settings.framesInFlight = inValue;

            m_frames.resize(inValue);
        }

        const ResourceBudget& Instance::getResourceBudget() const
        {
            return m_settings.resourceBudget;
        }

        void Instance::setResourceBudget(const ResourceBudget& inValue)
        {
            m_settings.resourceBudget = inValue;
        }

        bool Instance::hasBackend() const
        {
            return m_backend && m_backend.get() != nullptr;
        }

        void Instance::reloadBackend()
        {
            if (!hasWindow())
            {
                return;
            }

            switch (m_window->getBackend())
            {
#if CHICANE_OPENGL
            case WindowBackend::OpenGL:
                m_backend = std::make_unique<OpenGLBackend>();

                break;
#endif

#if CHICANE_VULKAN
            case WindowBackend::Vulkan:
                m_backend = std::make_unique<VulkanBackend>();

                break;
#endif

            default:
                m_backend = std::make_unique<Backend>();

                break;
            }

            m_backend->setRenderer(this);

            m_backend->onInit();

            if (m_overlayWindow)
            {
                m_backend->setOverlayWindow(m_overlayWindow);
            }

            DrawTextureData screen;
            screen.reference   = SCREEN_TARGET_ID;
            screen.bIsStreamable = false;
            loadTexture(screen);

            markResourcesAsDirty();
        }

        void Instance::syncDirtyResources()
        {
            CH_TRACER_SCOPE_NAMED("Sync Resources");

            for (auto& [type, resource] : m_polyResources)
            {
                if (resource.isDirty())
                {
                    m_backend->onLoad(type, resource);

                    resource.markAsClean();
                }
            }

            if (m_textureResources.isDirty())
            {
                m_backend->onLoad(m_textureResources);

                m_textureResources.markAsClean();
            }

            if (m_skyResource.isDirty())
            {
                m_backend->onLoad(m_skyResource);

                m_skyResource.markAsClean();
            }
        }

        void Instance::markResourcesAsDirty()
        {
            for (auto& [type, resource] : m_polyResources)
            {
                resource.markAsDirty();
            }

            m_textureResources.markAsDirty();

            m_skyResource.markAsDirty();
        }

        void Instance::resetResources()
        {
            for (auto& [type, resource] : m_polyResources)
            {
                resource.reset();
            }

            m_textureResources.reset();
            m_skyResource.reset();
        }

        Draw::Id Instance::resolvePolyId(const Draw::Reference& inReference)
        {
            Draw::Id id = findPoly(DrawPolyType::e3D, inReference);
            if (id > Draw::InvalidId)
            {
                return id;
            }

            if (m_fallbackPoly.isEmpty())
            {
                return Draw::InvalidId;
            }

            return findPoly(DrawPolyType::e3D, m_fallbackPoly);
        }

        Draw::Id Instance::resolveTextureId(const Draw::Reference& inReference, bool bInShouldUseDefault)
        {
            if (!inReference.isEmpty())
            {
                const Draw::Id id = findTexture(inReference);
                if (id > Draw::InvalidId)
                {
                    return id;
                }
            }

            if (!bInShouldUseDefault || m_fallbackTexture.isEmpty())
            {
                return Draw::InvalidId;
            }

            return findTexture(m_fallbackTexture);
        }

        void Instance::submitScene(const DrawPoly3DCommand& inCommand, const std::vector<ViewTargetCommand>& inViews)
        {
            CH_TRACER_SCOPE_NAMED("Scene Submit");

            useCamera(inCommand.camera);
            addLight(inCommand.lights);
            loadSky(inCommand.sky);

            {
                CH_TRACER_SCOPE_NAMED("View Targets");

                clearViewTargets();
                for (const ViewTargetCommand& draw : inViews)
                {
                    if (draw.width == 0 || draw.height == 0)
                    {
                        continue;
                    }

                    useViewTarget(draw.name);

                    Frame frame;
                    frame.useCamera(draw.command.camera);
                    frame.addLight(draw.command.lights);
                    frame.drawParticles(draw.command.particles);

                    for (const DrawPoly3DCommandMesh& mesh : draw.command.meshes)
                    {
                        DrawPoly3DInstance instance = mesh.instance;
                        if (!hasFeature(RendererFeature::Light))
                        {
                            instance.flags &= ~DrawPoly3DFlag::Lit;
                        }
                        for (std::uint8_t slot = 0; slot < TEXTURE_MATERIAL_COUNT; slot++)
                        {
                            instance.textures[slot] = resolveTextureId(
                                mesh.textures[slot],
                                slot == static_cast<std::uint8_t>(TextureMaterial::Albedo)
                            );
                        }

                        frame.draw(resolvePolyId(mesh.model), instance);
                    }

                    for (const DrawPoly3DCommandPoly& poly : draw.command.polys)
                    {
                        frame.draw(loadPoly(DrawPolyType::e3D, poly.data), poly.instance);
                    }

                    if (hasFeature(RendererFeature::Traces))
                    {
                        Vertex::List traces = Debug::getVertices();
                        if (!traces.empty())
                        {
                            DrawPoly3DCommandPoly poly;
                            poly.data.mode      = DrawPolyMode::Line;
                            poly.data.topology  = DrawPolyTopology::LineList;
                            poly.data.vertices  = std::move(traces);
                            poly.instance.flags = DrawPoly3DFlag::None;
                            frame.draw(loadPoly(DrawPolyType::e3D, poly.data), poly.instance);
                        }
                    }

                    setViewTarget(draw.name, std::move(frame), draw.width, draw.height);
                }
            }

            for (const DrawParticle& particle : inCommand.particles)
            {
                drawParticle(particle);
            }

            for (const DrawPoly3DCommandMesh& mesh : inCommand.meshes)
            {
                DrawPoly3DInstance instance = mesh.instance;
                if (!hasFeature(RendererFeature::Light))
                {
                    instance.flags &= ~DrawPoly3DFlag::Lit;
                }
                for (std::uint8_t slot = 0; slot < TEXTURE_MATERIAL_COUNT; slot++)
                {
                    instance.textures[slot] = resolveTextureId(
                        mesh.textures[slot],
                        slot == static_cast<std::uint8_t>(TextureMaterial::Albedo)
                    );
                }

                drawPoly(resolvePolyId(mesh.model), instance);
            }

            for (const DrawPoly3DCommandPoly& poly : inCommand.polys)
            {
                drawPoly(loadPoly(DrawPolyType::e3D, poly.data), poly.instance);
            }

            if (!hasFeature(RendererFeature::Traces))
            {
                return;
            }

            Vertex::List traces = Debug::getVertices();
            if (traces.empty())
            {
                return;
            }

            DrawPoly3DCommandPoly poly;
            poly.data.mode      = DrawPolyMode::Line;
            poly.data.topology  = DrawPolyTopology::LineList;
            poly.data.vertices  = std::move(traces);
            poly.instance.flags = DrawPoly3DFlag::None;
            drawPoly(loadPoly(DrawPolyType::e3D, poly.data), poly.instance);
        }

        void Instance::submitUI(const DrawPoly2DCommand& inCommand)
        {
            CH_TRACER_SCOPE_NAMED("UI Submit");

            for (const DrawPoly2DCommandFill& fill : inCommand.fills)
            {
                DrawPoly2DInstance instance = fill.instance;

                if (fill.bHasTexture)
                {
                    instance.texture = findTexture(fill.texture);

                    if (instance.texture <= Draw::InvalidId)
                    {
                        instance.texture = resolveTextureId(fill.texture, true);
                    }
                }

                instance.glyph = findGlyph(fill.glyph);

                if (instance.glyph <= Draw::InvalidId && fill.glyphOutline && !fill.glyphOutline->empty())
                {
                    DrawGlyphData data;
                    data.reference = fill.glyph;
                    data.boundsMin = fill.glyphMin;
                    data.boundsMax = fill.glyphMax;
                    data.points    = *fill.glyphOutline;

                    instance.glyph = loadGlyph(data);
                }

                Draw::Id polygon = findPoly(DrawPolyType::e2D, fill.polygon);

                if (polygon <= Draw::InvalidId)
                {
                    DrawPolyData data;
                    data.reference = fill.polygon;

                    if (fill.vertices)
                    {
                        data.vertices = *fill.vertices;
                    }

                    if (fill.indices)
                    {
                        data.indices = *fill.indices;
                    }

                    polygon = loadPoly(DrawPolyType::e2D, data);
                }

                drawPoly(polygon, instance);
            }
        }

        void Instance::submitOverlayUI(const DrawPoly2DCommand& inCommand)
        {
            CH_TRACER_SCOPE_NAMED("Overlay UI Submit");

            for (const DrawPoly2DCommandFill& fill : inCommand.fills)
            {
                DrawPoly2DInstance instance = fill.instance;

                if (fill.bHasTexture)
                {
                    instance.texture = findTexture(fill.texture);

                    if (instance.texture <= Draw::InvalidId)
                    {
                        instance.texture = resolveTextureId(fill.texture, true);
                    }
                }

                instance.glyph = findGlyph(fill.glyph);

                if (instance.glyph <= Draw::InvalidId && fill.glyphOutline && !fill.glyphOutline->empty())
                {
                    DrawGlyphData data;
                    data.reference = fill.glyph;
                    data.boundsMin = fill.glyphMin;
                    data.boundsMax = fill.glyphMax;
                    data.points    = *fill.glyphOutline;

                    instance.glyph = loadGlyph(data);
                }

                Draw::Id polygon = findPoly(DrawPolyType::e2D, fill.polygon);

                if (polygon <= Draw::InvalidId)
                {
                    DrawPolyData data;
                    data.reference = fill.polygon;

                    if (fill.vertices)
                    {
                        data.vertices = *fill.vertices;
                    }

                    if (fill.indices)
                    {
                        data.indices = *fill.indices;
                    }

                    polygon = loadPoly(DrawPolyType::e2D, data);
                }

                m_overlayFrame.draw(polygon, instance);
            }
        }

        DrawPolyResource& Instance::getPolyResource(DrawPolyType inType)
        {
            return m_polyResources[inType];
        }
    }
}