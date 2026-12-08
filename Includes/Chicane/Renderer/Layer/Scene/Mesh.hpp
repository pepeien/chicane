#pragma once

#include <vector>

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Layer.hpp"
#include "Chicane/Renderer/RHI/BindGroup.hpp"
#include "Chicane/Renderer/RHI/BindGroup/Layout.hpp"
#include "Chicane/Renderer/RHI/Pipeline.hpp"

namespace Chicane
{
    namespace Renderer
    {
        class CHICANE_RENDERER LSceneMesh : public Layer
        {
        public:
            LSceneMesh();

        public:
            void onInit() override;
            void onDestruction() override;

            void onRender(const Frame& inFrame, void* inData) override;

        private:
            RHI::Pipeline               m_pipeline;
            RHI::Pipeline               m_ignoreDepthPipeline;
            RHI::BindGroupLayout        m_layout;
            RHI::BindGroupLayout        m_textureLayout;
            std::vector<RHI::BindGroup> m_groups;
        };
    }
}
