#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <memory>

#include "Chicane/Core/List/Push.hpp"

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Backend/Status.hpp"
#include "Chicane/Renderer/Backend/ViewTargetSlot.hpp"
#include "Chicane/Renderer/Feature.hpp"
#include "Chicane/Renderer/Draw.hpp"
#include "Chicane/Renderer/Draw/Poly/Type.hpp"
#include "Chicane/Renderer/Draw/Poly/Resource.hpp"
#include "Chicane/Renderer/Draw/Sky.hpp"
#include "Chicane/Renderer/Draw/Sky/Resource.hpp"
#include "Chicane/Renderer/Draw/Texture.hpp"
#include "Chicane/Renderer/Draw/Texture/Resource.hpp"
#include "Chicane/Renderer/Frame.hpp"
#include "Chicane/Renderer/Resource.hpp"
#include "Chicane/Renderer/Layer.hpp"
#include "Chicane/Renderer/RHI/Buffer.hpp"
#include "Chicane/Renderer/RHI/Device.hpp"
#include "Chicane/Renderer/RHI/Frame.hpp"
#include "Chicane/Renderer/RHI/Image.hpp"
#include "Chicane/Renderer/RHI/Scissor.hpp"
#include "Chicane/Core/Window.hpp"
#include "Chicane/Renderer/RHI/Viewport.hpp"

namespace Chicane
{
    namespace Renderer
    {
        class Instance;

        class CHICANE_RENDERER Backend
        {
            friend Instance;

        public:
            using LayerList = std::vector<std::shared_ptr<Layer>>;

        public:
            Backend();
            virtual ~Backend() = default;

        public:
            virtual bool captureScreen(std::uint32_t&              outWidth,
                                       std::uint32_t&              outHeight,
                                       std::vector<unsigned char>& outRgba);
            // Lifecycle
            virtual void onInit();
            virtual void onShutdown();
            // Event
            virtual void onResize();
            virtual void onLoad(DrawPolyType inType, const DrawPolyResource& inResource);
            virtual void onLoad(const DrawTextureResource& inResources);
            virtual void onLoad(const DrawSkyResource& inResource);
            // Render
            virtual void onBeginRender();
            virtual void onRender(const Frame& inFrame);
            virtual void onEndRender();
            virtual Draw::Id getScreenTextureId() const;
            virtual RHI::Viewport getRHIViewport(Layer* inLayer) const;
            virtual RHI::Scissor getRHIScissor(Layer* inLayer) const;

        protected:
            virtual void discardViewTarget(RHI::Image inImage);

        public:
            bool isPreviewPass() const;
            bool hasFeature(RendererFeature inFeature) const;
            bool isStatus(BackendStatus inValue) const;
            // Renderer
            const Instance* getRenderer() const;
            // View
            int registerViewTarget(const String& inName);
            int viewTargetSlot(const String& inName) const;
            Draw::Id viewTargetTexture(std::uint32_t inSlot) const;
            RHI::Image viewTargetImage(std::uint32_t inSlot) const;
            RHI::Image viewPlaceholder() const;
            // Layer
            std::vector<Layer*> findLayers(std::function<bool(const Layer* inLayer)> inPredicate) const;
            void removeLayer(const String& inId);
            template <typename Target = Layer>
            inline Target* getLayer(const String& inId) const
            {
                auto found = std::find_if(m_layers.begin(),
                                          m_layers.end(),
                                          [&inId](const std::shared_ptr<Layer>& inLayer)
                                          { return inLayer->getId().equals(inId); });

                if (found == m_layers.end())
                {
                    return nullptr;
                }

                return static_cast<Target*>(found->get());
            }
            template <typename Target = Layer, typename... Params>
            inline void addLayer(const ListPush<Layer*>& inSettings, Params... inParams)
            {
                LayerList::iterator location = inSettings.predicate
                                                   ? std::find_if(m_layers.begin(),
                                                                  m_layers.end(),
                                                                  [&](const std::shared_ptr<Layer>& inLayer)
                                                                  { return inSettings.predicate(inLayer.get()); })
                                                   : m_layers.end();

                switch (inSettings.strategy)
                {
                case ListPushStrategy::Back:
                    location = m_layers.insert(m_layers.end(), std::make_shared<Target>(inParams...));

                    break;

                case ListPushStrategy::Front:
                    location = m_layers.insert(m_layers.begin(), std::make_shared<Target>(inParams...));

                    break;

                case ListPushStrategy::After:
                    location = location != m_layers.end()
                                   ? m_layers.insert(location + 1, std::make_shared<Target>(inParams...))
                                   : m_layers.insert(m_layers.end(), std::make_shared<Target>(inParams...));

                    break;

                case ListPushStrategy::Before:
                    location = location != m_layers.end()
                                   ? m_layers.insert(location, std::make_shared<Target>(inParams...))
                                   : m_layers.insert(m_layers.end(), std::make_shared<Target>(inParams...));

                    break;

                case ListPushStrategy::Replace:
                    if (location == m_layers.end())
                    {
                        location = m_layers.insert(m_layers.end(), std::make_shared<Target>(inParams...));

                        break;
                    }

                    location->get()->onDestruction();
                    *location = std::make_shared<Target>(inParams...);
                    location->get()->setBackend(this);
                    location->get()->onInit();

                    return;

                default:
                    location = m_layers.insert(m_layers.end(), std::make_shared<Target>(inParams...));

                    break;
                }

                location->get()->setBackend(this);
                location->get()->onInit();
            }
            std::size_t getResourceSize(Resource inType);
            std::size_t getResourceBudget(Resource inType);
            std::uint32_t getResourceBudgetCount(Resource inType);
            // RHI
            RHI::Device* getRHIDevice() const;
            // Telemetry
            float getGpuDelta() const;

        protected:
            bool isScreenComposited(const Frame& inFrame) const;
            static bool isViewTargetLayer(const Layer* inLayer);
            // Layer
            Viewport getLayerViewport(Layer* inLayer) const;
            void renderLayers(const Frame&                              inFrame,
                              void*                                     inData   = nullptr,
                              std::function<bool(const Layer* inLayer)> inFilter = nullptr);
            void shutdownLayers();
            void rebuildLayers();
            void destroyLayers();
            void setVRAM(std::size_t inBytes);
            void setGpuDelta(float inMilliseconds);
            void assignViewTargetTexture(std::uint32_t inSlot, Draw::Id inTexture);
            void prepareViewTargets();
            void renderViewTargets(RHI::Frame& ioFrame, bool bInShouldFlipY);
            void destroyViewTargets();
            void ensureViewPlaceholder();
            void ensureViewTarget(std::uint32_t inSlot, std::uint32_t inWidth, std::uint32_t inHeight);
            void uploadViewTarget(std::uint32_t inSlot, const Frame& inFrame, bool bInShouldFlipY);
            void drawViewTarget(std::uint32_t inSlot, const Frame& inFrame, RHI::Frame& ioFrame);
            RHI::Scissor previewScissor() const;

        private:
            void setRenderer(const Instance* inValue);

        protected:
            bool                                               m_bIsPreviewPass;
            const Instance*                                    m_renderer;
            LayerList                                          m_layers;
            std::unique_ptr<RHI::Device>                       m_rhi;
            std::size_t                                        m_VRAM;
            float                                              m_gpuDelta;
            RHI::Viewport                                      m_previewViewport;
            std::array<BackendViewTargetSlot, VIEW_TARGET_MAX> m_viewSlots;
            std::uint32_t                                      m_viewSlotCount;
            RHI::Image                                         m_viewPlaceholder;

        private:
            BackendStatus m_status;
        };
    }
}