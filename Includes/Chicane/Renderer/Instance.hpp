#pragma once

#include <atomic>
#include <memory>
#include <unordered_map>
#include <vector>

#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"
#include "Chicane/Core/Image.hpp"
#include "Chicane/Core/Mailbox.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/View.hpp"
#include "Chicane/Core/Window.hpp"
#include "Chicane/Core/Window/Backend.hpp"

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Backend.hpp"
#include "Chicane/Renderer/Draw.hpp"
#include "Chicane/Renderer/Feature.hpp"
#include "Chicane/Renderer/Draw/Glyph/Data.hpp"
#include "Chicane/Renderer/Draw/Poly/2D/Command.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Command.hpp"
#include "Chicane/Renderer/Draw/Poly/Data.hpp"
#include "Chicane/Renderer/Draw/Poly/Type.hpp"
#include "Chicane/Renderer/Draw/Texture.hpp"
#include "Chicane/Renderer/Draw/Texture/Data.hpp"
#include "Chicane/Renderer/Draw/Texture/Resource.hpp"
#include "Chicane/Renderer/Draw/Sky.hpp"
#include "Chicane/Renderer/Draw/Sky/Data.hpp"
#include "Chicane/Renderer/Draw/Sky/Resource.hpp"
#include "Chicane/Renderer/Frame.hpp"
#include "Chicane/Renderer/Frame/Submit.hpp"
#include "Chicane/Renderer/Instance/ViewTarget.hpp"
#include "Chicane/Renderer/Settings.hpp"
#include "Chicane/Renderer/Target.hpp"
#include "Chicane/Renderer/Texture/Streamer.hpp"
#include "Chicane/Renderer/View/Target.hpp"
#include "Chicane/Renderer/Viewport.hpp"

namespace Chicane
{
    class Instance;

    namespace Renderer
    {
        class CHICANE_RENDERER Instance
        {
        public:
            friend class ::Chicane::Instance;

        public:
            Instance();

        public:
            // Lifecycle
            void init(const Settings& inSettings);
            void shutdown();

            // Render
            void render(const FrameSubmit& inSubmit = {});
            std::unique_ptr<Image> captureScreen();

            // Queue
            void queuePoly(const DrawPolyData& inData);
            void queueTexture(const DrawTextureData& inData);
            void queueGlyph(const DrawGlyphData& inData);
            void uploadQueued();

            // Fallback
            void setFallbackPoly(const Draw::Reference& inReference);
            void setFallbackTexture(const Draw::Reference& inReference);

            // View
            void useCamera(const View& inData);
            void useViewTarget(const String& inName);
            void setViewTarget(const String& inName, Frame inFrame, std::uint32_t inWidth, std::uint32_t inHeight);
            void clearViewTargets();
            const std::vector<InstanceViewTarget>& getViewTargets() const;
            void addLight(const Light& inData);
            void addLight(const Light::List& inData);

            // Frame
            Frame& getCurrentFrame();
            const Frame& getCurrentFrame() const;

            // Render
            Draw::Id findPoly(DrawPolyType inType, const Draw::Reference& inReference);
            Draw::Id loadPoly(DrawPolyType inType, const DrawPolyData& inData);

            template <typename T>
            inline void drawPoly(DrawPolyType inType, const Draw::Reference& inReference, const T& inInstance)
            {
                drawPoly(findPoly(inType, inReference), inInstance);
            }

            template <typename T>
            inline void drawPoly(Draw::Id inId, const T& inInstance)
            {
                getCurrentFrame().draw(inId, inInstance);
            }

            Draw::Id findGlyph(const Draw::Reference& inReference);
            Draw::Id loadGlyph(const DrawGlyphData& inData);

            Draw::Id findTexture(const Draw::Reference& inReference);
            Draw::Id loadTexture(const DrawTextureData& inData);

            Draw::Id findTarget(const Draw::Reference& inReference);

            Draw::Id findSky(const Draw::Reference& inReference);
            Draw::Id loadSky(const DrawSkyData& inData);

            void drawParticle(const DrawParticle& inData);
            void drawParticles(const DrawParticle::List& inData);

            // Feature
            void enableFeature(RendererFeature inFeature);
            void disableFeature(RendererFeature inFeature);
            void toggleFeature(RendererFeature inFeature);
            RendererFeature getFeature() const;
            bool hasFeature(RendererFeature inFeature) const;

            float getGpuDelta() const;

            // Window
            bool hasWindow() const;
            const Window* getWindow() const;
            void setWindow(const Window* inWindow);
            const Window* getOverlayWindow() const;
            void setOverlayWindow(const Window* inWindow);
            void resizeOverlay();

            // Settings
            Vec<2, std::uint32_t> getResolution() const;
            void setResolution(const Vec<2, std::uint32_t>& inValue);

            std::uint32_t getFrameInFlighCount() const;
            void setFramesInFlight(std::uint32_t inValue);

            const ResourceBudget& getResourceBudget() const;
            void setResourceBudget(const ResourceBudget& inValue);

            // Backend
            bool hasBackend() const;

            template <typename Target = Layer, typename... Params>
            inline void addBackendLayer(const ListPush<Layer*>& inSettings, Params... inParams)
            {
                m_backend->addLayer<Target>(inSettings, inParams...);
            }

            void removeBackendLayer(const String& inId);

        private:
            // Backend
            void reloadBackend();

            // Draw
            void syncDirtyResources();
            void markResourcesAsDirty();
            void resetResources();

            void submitScene(const DrawPoly3DCommand& inCommand, const std::vector<ViewTargetCommand>& inViews);
            void submitUI(const DrawPoly2DCommand& inCommand);
            void submitOverlayUI(const DrawPoly2DCommand& inCommand);
            void present();

            Draw::Id resolvePolyId(const Draw::Reference& inReference);
            Draw::Id resolveTextureId(const Draw::Reference& inReference, bool bInShouldUseDefault);

            DrawPolyResource& getPolyResource(DrawPolyType inType);

        private:
            // Window
            const Window*                   m_window;
            const Window*                   m_overlayWindow;
            Frame                           m_overlayFrame;

            // Settings
            Settings                        m_settings;

            // Frame
            std::vector<Frame>              m_frames;
            std::uint32_t                   m_currentFrame;
            std::vector<InstanceViewTarget> m_viewTargets;

            // Draw
            DrawPolyResource::Map           m_polyResources;
            DrawTextureResource             m_textureResources;
            DrawSkyResource                 m_skyResource;
            TextureStreamer                 m_textureStreamer;
            Mailbox<DrawPolyData>           m_pendingPolys;
            Mailbox<DrawTextureData>        m_pendingTextures;
            Mailbox<DrawGlyphData>          m_pendingGlyphs;
            Draw::Reference                 m_fallbackPoly;
            Draw::Reference                 m_fallbackTexture;

            // Feature
            std::atomic<std::uint16_t>      m_features;

            // Backend
            std::unique_ptr<Backend>        m_backend;
        };
    }
}