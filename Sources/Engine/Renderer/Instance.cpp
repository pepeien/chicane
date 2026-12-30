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
#include "Chicane/Renderer/Draw/Poly/Flags.hpp"
#include "Chicane/Renderer/Draw/Texture/Flags.hpp"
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
              m_settings({}),
              m_features(static_cast<std::uint16_t>(RendererFeature::Default)),
              m_backend(nullptr)
        {
            m_draw.fallbackPoly    = Draw::InvalidReference;
            m_draw.fallbackTexture = Draw::InvalidReference;
        }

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

            present();
        }

        void Instance::queuePoly(const DrawPolyData& inData)
        {
            m_draw.pendingPolys.push(inData);
        }

        void Instance::queueTexture(const DrawTextureData& inData)
        {
            m_draw.pendingTextures.push(inData);
        }

        void Instance::queueGlyph(const DrawGlyphData& inData)
        {
            m_draw.pendingGlyphs.push(inData);
        }

        void Instance::uploadQueued()
        {
            CH_TRACER_SCOPE_SLICE("Renderer", "Instance", "Upload");

            for (const DrawPolyData& data : m_draw.pendingPolys.drain())
            {
                loadPoly(DrawPolyType::e3D, data);
            }

            for (const DrawTextureData& data : m_draw.pendingTextures.drain())
            {
                loadTexture(data);
            }

            for (const DrawGlyphData& data : m_draw.pendingGlyphs.drain())
            {
                loadGlyph(data);
            }
        }

        void Instance::setFallbackPoly(const Draw::Reference& inReference)
        {
            m_draw.fallbackPoly = inReference;
        }

        void Instance::setFallbackTexture(const Draw::Reference& inReference)
        {
            m_draw.fallbackTexture = inReference;
        }

        void Instance::present()
        {
            if (!hasBackend())
            {
                return;
            }

            CH_TRACER_SCOPE_SLICE("Renderer", "Instance", "Present");

            syncDirtyResources();

            Frame& currentFrame = getCurrentFrame();

            currentFrame.setFeature(getFeature());
            currentFrame.setup(m_draw.polyResources);
            currentFrame.setup(m_draw.skyResource);

            {
                CH_TRACER_SCOPE_SLICE("Renderer", "Instance", "Stream");

                m_draw.textureStreamer.tick(
                    currentFrame,
                    m_draw.textureResources,
                    m_backend->getResourceBudget(Resource::Texture),
                    getResolution().y
                );
            }

            if (m_draw.textureResources.isDirty())
            {
                m_backend->onLoad(m_draw.textureResources);
                m_draw.textureResources.markAsClean();
            }

            for (InstanceViewTarget& target : m_frames.viewTargets)
            {
                target.frame.setFeature(getFeature());
                target.frame.setup(m_draw.polyResources);
                target.frame.setup(m_draw.skyResource);
            }

            {
                CH_TRACER_SCOPE_SLICE("Renderer", "Instance", "Draw");

                m_backend->onBeginRender();
                m_backend->onRender(currentFrame);
                m_backend->onEndRender();
            }

            currentFrame.reset();

            for (InstanceViewTarget& target : m_frames.viewTargets)
            {
                target.frame.reset();
            }

            m_frames.viewTargets.clear();
            resetResources();
            Debug::prune(true);

            m_frames.current = (m_frames.current + 1) % m_frames.frames.size();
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
            data.reference     = inName;
            data.bIsStreamable = false;
            loadTexture(data);
        }

        void Instance::setViewTarget(const String& inName, Frame inFrame, std::uint32_t inWidth, std::uint32_t inHeight)
        {
            if (inName.isEmpty() || inName.equals(SCREEN_TARGET_ID) || inWidth == 0 || inHeight == 0)
            {
                return;
            }

            for (InstanceViewTarget& target : m_frames.viewTargets)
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
            m_frames.viewTargets.push_back(std::move(target));
        }

        void Instance::clearViewTargets()
        {
            m_frames.viewTargets.clear();
        }

        const std::vector<InstanceViewTarget>& Instance::getViewTargets() const
        {
            return m_frames.viewTargets;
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
            return m_frames.frames.at(m_frames.current);
        }

        const Frame& Instance::getCurrentFrame() const
        {
            return m_frames.frames.at(m_frames.current);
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
            return m_draw.textureResources.findId(inReference);
        }

        Draw::Id Instance::loadTexture(const DrawTextureData& inData)
        {
            return m_draw.textureResources.add(inData);
        }

        Draw::Id Instance::findTarget(const Draw::Reference& inReference)
        {
            return findTexture(inReference);
        }

        Draw::Id Instance::findSky(const Draw::Reference& inReference)
        {
            return m_draw.skyResource.findId(inReference);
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
                m_draw.skyResource.clear();

                return Draw::InvalidId;
            }

            m_draw.skyResource.exposure   = inData.exposure;
            m_draw.skyResource.bIsVisible = inData.bIsVisible;

            DrawSky sky;
            sky.reference = inData.reference;
            sky.kind      = inData.kind;

            for (const Draw::Reference& texture : inData.textures)
            {
                const DrawTexture& draw = m_draw.textureResources.getDraw(texture);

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
                const DrawSky& current = m_draw.skyResource.getDraw();
                bool           bIsSame = current.kind == sky.kind && current.model.id == sky.model.id &&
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

            m_draw.skyResource.add(sky);

            return m_draw.skyResource.findId(sky.reference);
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

            m_frames.frames.resize(inValue);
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

            DrawTextureData screen;
            screen.reference     = SCREEN_TARGET_ID;
            screen.bIsStreamable = false;
            loadTexture(screen);

            markResourcesAsDirty();
        }

        void Instance::syncDirtyResources()
        {
            CH_TRACER_SCOPE_SLICE("Renderer", "Instance", "Sync");

            for (auto& [type, resource] : m_draw.polyResources)
            {
                if (resource.isDirty())
                {
                    m_backend->onLoad(type, resource);

                    resource.markAsClean();
                }
            }

            if (m_draw.textureResources.isDirty())
            {
                m_backend->onLoad(m_draw.textureResources);
                m_draw.textureResources.markAsClean();
            }

            if (m_draw.skyResource.isDirty())
            {
                m_backend->onLoad(m_draw.skyResource);

                m_draw.skyResource.markAsClean();
            }
        }

        void Instance::markResourcesAsDirty()
        {
            for (auto& [type, resource] : m_draw.polyResources)
            {
                resource.markAsDirty();
            }

            m_draw.textureResources.markAsDirty();

            m_draw.skyResource.markAsDirty();
        }

        void Instance::resetResources()
        {
            for (auto& [type, resource] : m_draw.polyResources)
            {
                resource.reset();
            }

            m_draw.textureResources.reset();
            m_draw.skyResource.reset();
        }

        Draw::Id Instance::resolvePolyId(const Draw::Reference& inReference)
        {
            Draw::Id id = findPoly(DrawPolyType::e3D, inReference);

            if (id > Draw::InvalidId)
            {
                return id;
            }

            if (m_draw.fallbackPoly.isEmpty())
            {
                return Draw::InvalidId;
            }

            return findPoly(DrawPolyType::e3D, m_draw.fallbackPoly);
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

            if (!bInShouldUseDefault || m_draw.fallbackTexture.isEmpty())
            {
                return Draw::InvalidId;
            }

            return findTexture(m_draw.fallbackTexture);
        }

        void Instance::classifySceneInstance(DrawPoly3DInstance& outInstance, Draw::Id inPolyId)
        {
            outInstance.flags &= ~(DrawPoly3DFlag::Translucent | DrawPoly3DFlag::Mixed);

            const DrawPoly& poly                = getPolyResource(DrawPolyType::e3D).getDraw(inPolyId);
            bool            bVertexOpaque       = poly.has(DrawPolyFlags::OpaqueCoverage);
            bool            bVertexTranslucent  = poly.has(DrawPolyFlags::TranslucentCoverage);
            bool            bTextureOpaque      = true;
            bool            bTextureTranslucent = false;

            const Draw::Id opacityId = outInstance.textures[static_cast<std::uint8_t>(TextureMaterial::Opacity)];
            const Draw::Id albedoId  = outInstance.textures[static_cast<std::uint8_t>(TextureMaterial::Albedo)];

            if (opacityId > Draw::InvalidId)
            {
                const DrawTexture& texture = m_draw.textureResources.getDraw(opacityId);
                bTextureOpaque             = texture.has(DrawTextureFlags::OpaqueMask);
                bTextureTranslucent        = texture.has(DrawTextureFlags::TranslucentMask);
            }

            if (!(opacityId > Draw::InvalidId) && albedoId > Draw::InvalidId)
            {
                const DrawTexture& texture = m_draw.textureResources.getDraw(albedoId);
                bTextureOpaque             = texture.has(DrawTextureFlags::OpaqueAlpha);
                bTextureTranslucent        = texture.has(DrawTextureFlags::TranslucentAlpha);
            }

            const bool bTranslucent = bVertexTranslucent || bTextureTranslucent;
            const bool bOpaque      = bVertexOpaque && bTextureOpaque;

            if (bTranslucent)
            {
                outInstance.flags |= DrawPoly3DFlag::Translucent;
            }

            if (bTranslucent && bOpaque)
            {
                outInstance.flags |= DrawPoly3DFlag::Mixed;
            }
        }

        void Instance::submitScene(const DrawPoly3DCommand& inCommand, const std::vector<ViewTargetCommand>& inViews)
        {
            CH_TRACER_SCOPE_SLICE("Renderer", "Instance", "Scene");

            useCamera(inCommand.camera);
            addLight(inCommand.lights);
            loadSky(inCommand.sky);

            {
                CH_TRACER_SCOPE_SLICE("Renderer", "Instance", "ViewTargets");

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

                        const Draw::Id polyId = resolvePolyId(mesh.model);

                        classifySceneInstance(instance, polyId);
                        frame.draw(polyId, instance);
                    }

                    for (const DrawPoly3DCommandPoly& poly : draw.command.polys)
                    {
                        DrawPoly3DInstance instance = poly.instance;
                        const Draw::Id     polyId   = loadPoly(DrawPolyType::e3D, poly.data);

                        classifySceneInstance(instance, polyId);
                        frame.draw(polyId, instance);
                    }

                    if (hasFeature(RendererFeature::Traces))
                    {
                        Vertex::List traces = Debug::getVertices();

                        if (!traces.empty())
                        {
                            DrawPoly3DCommandPoly poly;
                            poly.data.mode        = DrawPolyMode::Line;
                            poly.data.topology    = DrawPolyTopology::LineList;
                            poly.data.vertices    = std::move(traces);
                            poly.instance.flags   = DrawPoly3DFlag::None;
                            const Draw::Id polyId = loadPoly(DrawPolyType::e3D, poly.data);

                            classifySceneInstance(poly.instance, polyId);
                            frame.draw(polyId, poly.instance);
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

                const Draw::Id polyId = resolvePolyId(mesh.model);

                classifySceneInstance(instance, polyId);
                drawPoly(polyId, instance);
            }

            for (const DrawPoly3DCommandPoly& poly : inCommand.polys)
            {
                DrawPoly3DInstance instance = poly.instance;
                const Draw::Id     polyId   = loadPoly(DrawPolyType::e3D, poly.data);

                classifySceneInstance(instance, polyId);
                drawPoly(polyId, instance);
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
            poly.data.mode        = DrawPolyMode::Line;
            poly.data.topology    = DrawPolyTopology::LineList;
            poly.data.vertices    = std::move(traces);
            poly.instance.flags   = DrawPoly3DFlag::None;
            const Draw::Id polyId = loadPoly(DrawPolyType::e3D, poly.data);

            classifySceneInstance(poly.instance, polyId);
            drawPoly(polyId, poly.instance);
        }

        void Instance::submitUI(const DrawPoly2DCommand& inCommand)
        {
            CH_TRACER_SCOPE_SLICE("Renderer", "Instance", "UI");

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

        DrawPolyResource& Instance::getPolyResource(DrawPolyType inType)
        {
            return m_draw.polyResources[inType];
        }
    }
}