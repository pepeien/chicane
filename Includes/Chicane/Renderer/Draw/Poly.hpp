#pragma once

#include <cstdint>
#include <map>
#include <vector>

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Draw.hpp"
#include "Chicane/Renderer/Draw/Poly/Flags.hpp"
#include "Chicane/Renderer/Draw/Poly/Mode.hpp"
#include "Chicane/Renderer/Draw/Poly/Topology.hpp"
#include "Chicane/Renderer/Draw/Poly/Type.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER DrawPoly : Draw
        {
        public:
            using List = std::vector<DrawPoly>;
            using Map  = std::map<DrawPolyType, List>;

        public:
            static inline const DrawPoly& sEmpty()
            {
                static const DrawPoly result;
                return result;
            }

        public:
            bool isLineList() const { return topology == DrawPolyTopology::LineList || indexCount == 0; }

            bool has(DrawPolyFlags inFlag) const { return Renderer::has(flags, inFlag); }

        public:
            DrawPolyMode     mode          = DrawPolyMode::Fill;
            DrawPolyTopology topology      = DrawPolyTopology::TriangleList;
            std::uint32_t    vertexStart   = 0U;
            std::uint32_t    vertexCount   = 0U;
            std::uint32_t    indexStart    = 0U;
            std::uint32_t    indexCount    = 0U;
            std::uint32_t    instanceStart = 0U;
            std::uint32_t    instanceCount = 0U;
            DrawPolyFlags    flags         = DrawPolyFlags::OpaqueCoverage;
        };
    }
}
