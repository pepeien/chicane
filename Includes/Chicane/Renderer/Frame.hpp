#pragma once

#include <map>
#include <vector>

#include "Chicane/Core/Math/Vertex.hpp"
#include "Chicane/Core/View.hpp"

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Draw/Particle.hpp"
#include "Chicane/Renderer/Draw/Poly.hpp"
#include "Chicane/Renderer/Draw/Poly/2D/Instance.hpp"
#include "Chicane/Renderer/Draw/Poly/3D/Instance.hpp"
#include "Chicane/Renderer/Draw/Poly/Resource.hpp"
#include "Chicane/Renderer/Draw/Sky.hpp"
#include "Chicane/Renderer/Draw/Sky/Instance.hpp"
#include "Chicane/Renderer/Draw/Sky/Resource.hpp"
#include "Chicane/Renderer/Feature.hpp"
#include "Chicane/Renderer/Light.hpp"
#include "Chicane/Renderer/Viewport.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER Frame
        {
        public:
            // Draw
            bool hasDraws(DrawPolyType inType, DrawPolyMode inMode) const;
            bool hasShadowDraws() const;
            bool hasSceneDraws() const;
            bool hasOpaqueSceneDraws() const;
            bool hasTransparentSceneDraws() const;
            bool hasIgnoreDepthDraws() const;
            bool hasOpaqueIgnoreDepthDraws() const;
            bool hasTransparentIgnoreDepthDraws() const;
            bool hasForegroundDraws() const;
            bool hasOutlineDraws() const;
            bool isForegroundDraw(const DrawPoly& inDraw) const;
            DrawPoly::List getDraws(DrawPolyType inType, DrawPolyMode inMode) const;
            DrawPoly::List getShadowDraws() const;
            DrawPoly::List getSceneDraws() const;
            DrawPoly::List getOpaqueSceneDraws() const;
            DrawPoly::List getTransparentSceneDraws() const;
            DrawPoly::List getIgnoreDepthDraws() const;
            DrawPoly::List getOpaqueIgnoreDepthDraws() const;
            DrawPoly::List getTransparentIgnoreDepthDraws() const;
            DrawPoly::List getForegroundDraws() const;
            DrawPoly::List getDepthlessForegroundDraws() const;
            DrawPoly::List getOutlineDraws() const;
            const DrawPoly2DInstance::List& getInstances2D() const;
            void draw(Draw::Id inId, const DrawPoly2DInstance& inInstance);
            const DrawPoly3DInstance::List& getInstances3D() const;
            void draw(Draw::Id inId, const DrawPoly3DInstance& inInstance);

            // Light
            bool hasShadowCasterLights() const;
            const Light::List& getLights() const;
            void addLight(const Light::List& inData);
            void addLight(const Light& inData);

            // Particle
            bool hasParticles() const;
            const DrawParticle::List& getParticles() const;
            void drawParticle(const DrawParticle& inData);
            void drawParticles(const DrawParticle::List& inData);

            // Immediate
            bool hasImmediateVertices() const;
            bool hasImmediateIndices() const;
            const Vertex::List& getImmediateVertices() const;
            const Vertex::Indices& getImmediateIndices() const;

            // Feature
            bool hasFeature(RendererFeature inFeature) const;
            void setFeature(RendererFeature inValue);
            RendererFeature getFeature() const;

            // Lifecycle
            void reset();
            void setup(const DrawPolyResource::Map& inResources);
            void setup(const DrawSkyResource& inResource);

            // View
            const View& getCamera() const;
            void useCamera(const View& inData);

            // Sky
            const DrawSkyInstance& getSkyInstance() const;

        protected:
            // Draw
            bool anyInstance3D(bool (*inPredicate)(const DrawPoly3DInstance&)) const;
            void refresh2DDraws();
            void refresh3DDraws();
            void rebuildInstances3D();
            DrawPoly::List splitDraws(bool (*inPredicate)(const DrawPoly3DInstance&)) const;

            // Lifecycle
            void resetCamera();
            void resetLights();
            void reset2DDraws();
            void reset3DDraws();

        protected:
            // View
            View                     m_camera = {};
            Light::List              m_lights = {};

            // Poly
            DrawPoly::Map            m_polys = {};

            // Batches
            DrawPoly::List           m_2DBatches = {};

            // Instances
            DrawPoly3DInstance::Map  m_3DInstances       = {};
            DrawPoly3DInstance::List m_3DInstancesFlat   = {};
            DrawPoly2DInstance::List m_2DInstances       = {};
            DrawSkyInstance          m_skyInstance       = {};
            DrawParticle::List       m_particles         = {};
            Vertex::List             m_immediateVertices = {};
            Vertex::Indices          m_immediateIndices  = {};
            RendererFeature          m_features          = RendererFeature::Default;
        };
    }
}
