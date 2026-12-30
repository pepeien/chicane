#include "Chicane/Runtime/Scene/Trace/Shape/Spline.hpp"

#include "Chicane/Runtime/Scene/Trace/Request.hpp"
#include "Chicane/Runtime/Scene/Trace/Shape/Utility.hpp"

#include <algorithm>
#include <cfloat>
#include <memory>

namespace Chicane
{
    SceneTraceShapeSpline::SceneTraceShapeSpline(const std::vector<Vec3>& inPoints)
        : points(inPoints)
    {}

    bool SceneTraceShapeSpline::isValid() const
    {
        for (std::size_t index = 1; index < points.size(); ++index)
        {
            if (SceneTraceShapeUtility::axisLength(points[index - 1], points[index]) > FLT_EPSILON)
            {
                return true;
            }
        }

        return false;
    }

    bool SceneTraceShapeSpline::intersects(const Vec3&, const Vec3&, const Bounds3D& inBounds, float& outEnter) const
    {
        if (!isValid())
        {
            return false;
        }

        float traveled = 0.0f;
        float best     = 0.0f;
        bool  bHit     = false;

        for (std::size_t index = 1; index < points.size(); ++index)
        {
            const Vec3& start  = points[index - 1];
            const Vec3& end    = points[index];
            const float length = SceneTraceShapeUtility::axisLength(start, end);

            if (length <= FLT_EPSILON)
            {
                continue;
            }

            float enter = 0.0f;

            if (inBounds.intersectsSegment(start, end, enter))
            {
                const float along = traveled + enter * length;

                if (!bHit || along < best)
                {
                    best = along;
                    bHit = true;
                }
            }

            traveled += length;
        }

        if (!bHit || traveled <= FLT_EPSILON)
        {
            return false;
        }

        outEnter = best / traveled;

        return true;
    }

    SceneTraceRequest SceneTraceRequest::sSpline(const std::vector<Vec3>& inPoints, float inCellSize)
    {
        SceneTraceRequest request;
        request.shape    = std::make_shared<SceneTraceShapeSpline>(inPoints);
        request.cellSize = std::max(inCellSize, FLT_EPSILON);

        if (inPoints.empty())
        {
            return request;
        }

        request.origin      = inPoints.front();
        request.destination = inPoints.back();

        if (request.getLength() > FLT_EPSILON)
        {
            return request;
        }

        Vec3        far  = inPoints.front();
        float       best = 0.0f;
        const Vec3& from = inPoints.front();

        for (const Vec3& point : inPoints)
        {
            const Vec3  delta    = point - from;
            const float distance = delta.dot(delta);

            if (distance > best)
            {
                best = distance;
                far  = point;
            }
        }

        request.destination = far;

        return request;
    }
}
