#pragma once

#include <cstdint>

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/DrawKind.hpp"
#include "Chicane/Grid/NodeId.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct DrawItem
        {
        public:
            std::uint32_t id         = 0;
            DrawKind      kind       = DrawKind::Quad;

            NodeId        node       = InvalidNode;
            std::uint32_t generation = 0;

            std::uint32_t payload    = 0;
        };
    }
}
