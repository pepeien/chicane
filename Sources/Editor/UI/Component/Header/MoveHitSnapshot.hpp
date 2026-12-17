#pragma once

#include <vector>

#include <Chicane/Core/Math/Bounds/2D.hpp>

namespace Editor
{
    struct HeaderMoveHitSnapshot
    {
    public:
        Chicane::Bounds2D              bounds;
        std::vector<Chicane::Bounds2D> controls;
        std::vector<Chicane::Bounds2D> overlays;
    };
}
