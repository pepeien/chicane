#pragma once

#include <vector>

#include "Chicane/Core/Math/Vec/Vec3.hpp"

#include "Chicane/Runtime/Scene/Trace/Shape.hpp"

namespace Chicane
{
    class CHICANE_RUNTIME SceneTraceShapeSpline : public SceneTraceShape
    {

    public:
        SceneTraceShapeSpline() = default;
        explicit SceneTraceShapeSpline(const std::vector<Vec3>& inPoints);

    public:
        bool isValid() const override;
        bool intersects(
            const Vec3& inOrigin, const Vec3& inDestination, const Bounds3D& inBounds, float& outEnter
        ) const override;

    public:
        std::vector<Vec3> points = {};
    };
}
