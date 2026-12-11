#pragma once

#include <cstddef>
#include <vector>

#include "Chicane/Core/Math/Vec/Vec4.hpp"

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Layer.hpp"
#include "Chicane/Renderer/RHI/BindGroup.hpp"
#include "Chicane/Renderer/RHI/BindGroup/Layout.hpp"
#include "Chicane/Renderer/RHI/Buffer.hpp"
#include "Chicane/Renderer/Layer/Scene/Line/Geometry.hpp"
#include "Chicane/Renderer/RHI/CommandList.hpp"
#include "Chicane/Renderer/RHI/Device.hpp"
#include "Chicane/Renderer/RHI/Pipeline.hpp"

namespace Chicane
{
    namespace Renderer
    {
        class CHICANE_RENDERER LSceneLine : public Layer
        {
        public:
            LSceneLine();
            explicit LSceneLine(const String& inId);

        public:
            void onInit() override;
            void onDestruction() override;

            bool onBeginRender(const Frame& inFrame) override;
            void onRender(const Frame& inFrame, void* inData) override;

        protected:
            virtual Vec4 getWireframeColor() const;
            virtual Vec4 getOutlineColor() const;

        private:
            bool shouldDrawMeshWireframe(const Frame& inFrame) const;
            bool shouldDrawLineList(const Frame& inFrame) const;
            bool shouldDrawOutline(const Frame& inFrame) const;
            LSceneLineGeometry& ensureImmediate(
                RHI::Device* inDevice, const Frame& inFrame, std::uint32_t inFrameIndex
            );
            void drawOutline(RHI::CommandList* inCommands, const Frame& inFrame, float inOffsetX, float inOffsetY);

        private:
            RHI::Pipeline                   m_meshPipeline;
            RHI::Pipeline                   m_linePipeline;
            RHI::Pipeline                   m_lineForegroundPipeline;
            RHI::Pipeline                   m_outlineMaskPipeline;
            RHI::Pipeline                   m_outlinePipeline;
            RHI::BindGroupLayout            m_layout;
            std::vector<RHI::BindGroup>     m_groups;
            std::vector<LSceneLineGeometry> m_immediate;
        };
    }
}
