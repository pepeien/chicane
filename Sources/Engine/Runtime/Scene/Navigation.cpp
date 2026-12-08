#include "Chicane/Runtime/Scene/Navigation.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <queue>
#include <utility>
#include <vector>

#include "Chicane/Core/Math/Bounds/3D.hpp"
#include "Chicane/Core/Math/Vec/Vec2.hpp"

#include "Chicane/Runtime/Scene.hpp"
#include "Chicane/Runtime/Scene/Actor.hpp"
#include "Chicane/Runtime/Scene/Component/Physics.hpp"

namespace Chicane
{
    namespace Navigation
    {
        namespace
        {
            constexpr int   MAX_SPAN = 64;
            constexpr float DIAGONAL = 1.41421356f;
            constexpr float MIN_CELL = 0.05f;

            struct Obstacle
            {
            public:
                Vec2 min = Vec2::sZero();
                Vec2 max = Vec2::sZero();
            };

            struct Grid
            {
            public:
                int                       width    = 0;
                int                       height   = 0;
                float                     cellSize = 1.0f;
                float                     originX  = 0.0f;
                float                     originY  = 0.0f;
                std::vector<std::uint8_t> blocked  = {};
            };

            struct Node
            {
            public:
                float g      = 0.0f;
                int   parent = -1;
                bool  closed = false;
            };

            struct OpenNode
            {
            public:
                float score = 0.0f;
                int   index = 0;

                bool operator>(const OpenNode& inOther) const { return score > inOther.score; }
            };

            bool belongsTo(const Object* inObject, const Object* inOwner)
            {
                if (!inObject || !inOwner)
                {
                    return false;
                }

                return inObject == inOwner || inObject->isDescendantOf(inOwner);
            }

            float horizontalLength(const Vec3& inValue)
            {
                return std::sqrt((inValue.x * inValue.x) + (inValue.y * inValue.y));
            }

            void fitSpan(float inAnchor, float inTarget, float inPad, float inCellSize, float& outMin, int& outSpan)
            {
                float minValue = std::min(inAnchor, inTarget) - inPad;
                float maxValue = std::max(inAnchor, inTarget) + inPad;
                int   span     = std::max(1, static_cast<int>(std::ceil((maxValue - minValue) / inCellSize)));

                if (span > MAX_SPAN)
                {
                    const float extent = static_cast<float>(MAX_SPAN) * inCellSize;
                    if (inTarget >= inAnchor)
                    {
                        minValue = inAnchor - inPad;
                    }
                    else
                    {
                        minValue = (inAnchor + inPad) - extent;
                    }

                    span = MAX_SPAN;
                }

                outMin  = minValue;
                outSpan = span;
            }

            bool segmentHits(const Vec2& inStart, const Vec2& inEnd, const Vec2& inMin, const Vec2& inMax)
            {
                const float deltaX = inEnd.x - inStart.x;
                const float deltaY = inEnd.y - inStart.y;
                float       t0     = 0.0f;
                float       t1     = 1.0f;

                const auto slab = [&t0, &t1](float inOrigin, float inDelta, float inBoundMin, float inBoundMax)
                {
                    if (std::abs(inDelta) <= 1.0e-6f)
                    {
                        return inOrigin >= inBoundMin && inOrigin <= inBoundMax;
                    }

                    const float inverse = 1.0f / inDelta;
                    float       nearT   = (inBoundMin - inOrigin) * inverse;
                    float       farT    = (inBoundMax - inOrigin) * inverse;
                    if (nearT > farT)
                    {
                        std::swap(nearT, farT);
                    }

                    t0 = std::max(t0, nearT);
                    t1 = std::min(t1, farT);

                    return t0 <= t1;
                };

                return slab(inStart.x, deltaX, inMin.x, inMax.x) && slab(inStart.y, deltaY, inMin.y, inMax.y);
            }

            void addBox(std::vector<Obstacle>& outObstacles, const Vec3& inMin, const Vec3& inMax, const Query& inQuery)
            {
                if (inMax.x <= inMin.x || inMax.y <= inMin.y)
                {
                    return;
                }

                const float step = std::max(0.35f, inQuery.cellSize * 0.25f);
                const float head = inQuery.from.z + std::max(inQuery.agentHalfHeight * 2.0f, 1.0f);
                if (inMax.z <= inQuery.from.z + step || inMin.z >= head)
                {
                    return;
                }

                Obstacle obstacle;
                obstacle.min = Vec2(inMin.x - inQuery.agentRadius, inMin.y - inQuery.agentRadius);
                obstacle.max = Vec2(inMax.x + inQuery.agentRadius, inMax.y + inQuery.agentRadius);
                outObstacles.push_back(obstacle);
            }

            void addBounds(std::vector<Obstacle>& outObstacles, const Bounds3D& inBounds, const Query& inQuery)
            {
                if (inBounds.isEmpty())
                {
                    return;
                }

                Vec3 min = inBounds.getMin().transformed;
                Vec3 max = inBounds.getMax().transformed;
                if (max.x <= min.x || max.y <= min.y)
                {
                    min = inBounds.getMin().base;
                    max = inBounds.getMax().base;
                }

                addBox(outObstacles, min, max, inQuery);
            }

            void collectObstacles(const Scene& inScene, const Query& inQuery, std::vector<Obstacle>& outObstacles)
            {
                for (CPhysics* physics : inScene.getComponents<CPhysics>())
                {
                    if (!physics || !physics->isActive() || !physics->hasBody() || physics->body.bIsSensor)
                    {
                        continue;
                    }

                    if (belongsTo(physics, inQuery.ignored) || belongsTo(physics->getParent(), inQuery.ignored))
                    {
                        continue;
                    }

                    addBounds(outObstacles, physics->body.bounds, inQuery);
                }

                for (Actor* actor : inScene.getActors())
                {
                    if (!actor || !actor->canCollide() || belongsTo(actor, inQuery.ignored))
                    {
                        continue;
                    }

                    if (actor->getBounds().isEmpty())
                    {
                        const Vec3  point  = actor->getTranslation();
                        const float radius = std::max(0.25f, inQuery.agentRadius);
                        const float height = std::max(1.0f, inQuery.agentHalfHeight);
                        addBox(
                            outObstacles,
                            point - Vec3(radius, radius, 0.0f),
                            point + Vec3(radius, radius, height),
                            inQuery
                        );

                        continue;
                    }

                    addBounds(outObstacles, actor->getBounds(), inQuery);
                }
            }

            bool lineClear(const std::vector<Obstacle>& inObstacles, const Vec3& inFrom, const Vec3& inTo)
            {
                const Vec2 start(inFrom.x, inFrom.y);
                const Vec2 end(inTo.x, inTo.y);

                for (const Obstacle& obstacle : inObstacles)
                {
                    if (segmentHits(start, end, obstacle.min, obstacle.max))
                    {
                        return false;
                    }
                }

                return true;
            }

            int cellIndex(const Grid& inGrid, int inX, int inY)
            {
                return inX + (inY * inGrid.width);
            }

            bool inside(const Grid& inGrid, int inX, int inY)
            {
                return inX >= 0 && inY >= 0 && inX < inGrid.width && inY < inGrid.height;
            }

            bool blocked(const Grid& inGrid, int inX, int inY)
            {
                return !inside(inGrid, inX, inY) ||
                       inGrid.blocked[static_cast<std::size_t>(cellIndex(inGrid, inX, inY))] != 0;
            }

            int cellOf(float inValue, float inOrigin, float inCellSize)
            {
                return static_cast<int>(std::floor((inValue - inOrigin) / inCellSize));
            }

            int clampCell(int inValue, int inSize)
            {
                if (inValue < 0)
                {
                    return 0;
                }

                if (inValue >= inSize)
                {
                    return inSize - 1;
                }

                return inValue;
            }

            bool findOpen(const Grid& inGrid, int& ioX, int& ioY, int inRadius)
            {
                if (!blocked(inGrid, ioX, ioY))
                {
                    return true;
                }

                for (int radius = 1; radius <= inRadius; ++radius)
                {
                    for (int y = -radius; y <= radius; ++y)
                    {
                        for (int x = -radius; x <= radius; ++x)
                        {
                            if (std::abs(x) != radius && std::abs(y) != radius)
                            {
                                continue;
                            }

                            const int nextX = ioX + x;
                            const int nextY = ioY + y;
                            if (blocked(inGrid, nextX, nextY))
                            {
                                continue;
                            }

                            ioX = nextX;
                            ioY = nextY;

                            return true;
                        }
                    }
                }

                return false;
            }

            void rasterize(Grid& outGrid, const std::vector<Obstacle>& inObstacles)
            {
                for (const Obstacle& obstacle : inObstacles)
                {
                    const int x0 = std::max(0, cellOf(obstacle.min.x, outGrid.originX, outGrid.cellSize));
                    const int y0 = std::max(0, cellOf(obstacle.min.y, outGrid.originY, outGrid.cellSize));
                    const int x1 =
                        std::min(outGrid.width - 1, cellOf(obstacle.max.x, outGrid.originX, outGrid.cellSize));
                    const int y1 =
                        std::min(outGrid.height - 1, cellOf(obstacle.max.y, outGrid.originY, outGrid.cellSize));

                    for (int y = y0; y <= y1; ++y)
                    {
                        for (int x = x0; x <= x1; ++x)
                        {
                            outGrid.blocked[static_cast<std::size_t>(cellIndex(outGrid, x, y))] = 1;
                        }
                    }
                }
            }

            float heuristic(int inX, int inY, int inGoalX, int inGoalY)
            {
                const int dx       = std::abs(inGoalX - inX);
                const int dy       = std::abs(inGoalY - inY);
                const int diagonal = std::min(dx, dy);
                const int straight = std::max(dx, dy) - diagonal;

                return (static_cast<float>(diagonal) * DIAGONAL) + static_cast<float>(straight);
            }

            Vec3 cellCenter(const Grid& inGrid, int inX, int inY, float inZ)
            {
                return Vec3(
                    inGrid.originX + (static_cast<float>(inX) + 0.5f) * inGrid.cellSize,
                    inGrid.originY + (static_cast<float>(inY) + 0.5f) * inGrid.cellSize,
                    inZ
                );
            }

            bool gridClear(const Grid& inGrid, const Vec3& inFrom, const Vec3& inTo)
            {
                const float distance = horizontalLength(inTo - inFrom);
                const int   steps    = std::max(1, static_cast<int>(std::ceil(distance / (inGrid.cellSize * 0.5f))));

                for (int step = 0; step <= steps; ++step)
                {
                    const float t     = static_cast<float>(step) / static_cast<float>(steps);
                    const float x     = inFrom.x + ((inTo.x - inFrom.x) * t);
                    const float y     = inFrom.y + ((inTo.y - inFrom.y) * t);
                    const int   cellX = cellOf(x, inGrid.originX, inGrid.cellSize);
                    const int   cellY = cellOf(y, inGrid.originY, inGrid.cellSize);
                    if (blocked(inGrid, cellX, cellY))
                    {
                        return false;
                    }
                }

                return true;
            }

            std::vector<Vec3> smooth(const Grid& inGrid, const std::vector<Vec3>& inPoints)
            {
                if (inPoints.size() < 3)
                {
                    return inPoints;
                }

                std::vector<Vec3> result;
                result.push_back(inPoints.front());

                std::size_t anchor = 0;
                while (anchor + 1 < inPoints.size())
                {
                    std::size_t furthest = anchor + 1;
                    for (std::size_t index = inPoints.size() - 1; index > anchor + 1; --index)
                    {
                        if (!gridClear(inGrid, inPoints[anchor], inPoints[index]))
                        {
                            continue;
                        }

                        furthest = index;

                        break;
                    }

                    result.push_back(inPoints[furthest]);
                    anchor = furthest;
                }

                return result;
            }

            Path search(const Grid& inGrid, const Query& inQuery)
            {
                Path path;

                const int rawStartX = cellOf(inQuery.from.x, inGrid.originX, inGrid.cellSize);
                const int rawStartY = cellOf(inQuery.from.y, inGrid.originY, inGrid.cellSize);
                const int rawGoalX  = cellOf(inQuery.to.x, inGrid.originX, inGrid.cellSize);
                const int rawGoalY  = cellOf(inQuery.to.y, inGrid.originY, inGrid.cellSize);

                const bool goalInside =
                    rawGoalX >= 0 && rawGoalY >= 0 && rawGoalX < inGrid.width && rawGoalY < inGrid.height;

                int startX = clampCell(rawStartX, inGrid.width);
                int startY = clampCell(rawStartY, inGrid.height);
                int goalX  = clampCell(rawGoalX, inGrid.width);
                int goalY  = clampCell(rawGoalY, inGrid.height);

                const int originalStartX = startX;
                const int originalStartY = startY;
                const int originalGoalX  = goalX;
                const int originalGoalY  = goalY;

                if (!findOpen(inGrid, startX, startY, 4) || !findOpen(inGrid, goalX, goalY, 6))
                {
                    return path;
                }

                const bool startMoved = startX != originalStartX || startY != originalStartY;
                const bool goalMoved  = goalX != originalGoalX || goalY != originalGoalY;
                const bool goalExact  = goalInside && !goalMoved;

                if (startX == goalX && startY == goalY)
                {
                    path.bWasFound = true;
                    path.points.push_back(goalExact ? inQuery.to : cellCenter(inGrid, goalX, goalY, inQuery.to.z));

                    return path;
                }

                const int         count = inGrid.width * inGrid.height;
                std::vector<Node> nodes(static_cast<std::size_t>(count));
                for (Node& node : nodes)
                {
                    node.g = 1.0e30f;
                }

                const int startIndex = cellIndex(inGrid, startX, startY);
                const int goalIndex  = cellIndex(inGrid, goalX, goalY);

                nodes[static_cast<std::size_t>(startIndex)].g      = 0.0f;
                nodes[static_cast<std::size_t>(startIndex)].parent = -1;

                std::priority_queue<OpenNode, std::vector<OpenNode>, std::greater<OpenNode>> open;
                open.push({heuristic(startX, startY, goalX, goalY), startIndex});

                bool reached = false;

                constexpr int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1};
                constexpr int DY[8] = {0, 0, 1, -1, 1, -1, 1, -1};

                while (!open.empty())
                {
                    const OpenNode current = open.top();
                    open.pop();

                    Node& node = nodes[static_cast<std::size_t>(current.index)];
                    if (node.closed)
                    {
                        continue;
                    }

                    node.closed = true;
                    if (current.index == goalIndex)
                    {
                        reached = true;

                        break;
                    }

                    const int x = current.index % inGrid.width;
                    const int y = current.index / inGrid.width;

                    for (int direction = 0; direction < 8; ++direction)
                    {
                        const int nextX = x + DX[direction];
                        const int nextY = y + DY[direction];
                        if (blocked(inGrid, nextX, nextY))
                        {
                            continue;
                        }

                        if (DX[direction] != 0 && DY[direction] != 0 &&
                            (blocked(inGrid, x + DX[direction], y) || blocked(inGrid, x, y + DY[direction])))
                        {
                            continue;
                        }

                        const int nextIndex = cellIndex(inGrid, nextX, nextY);
                        Node&     next      = nodes[static_cast<std::size_t>(nextIndex)];
                        if (next.closed)
                        {
                            continue;
                        }

                        const float step = (DX[direction] != 0 && DY[direction] != 0) ? DIAGONAL : 1.0f;
                        const float cost = node.g + step;
                        if (cost >= next.g)
                        {
                            continue;
                        }

                        next.g      = cost;
                        next.parent = current.index;
                        open.push({cost + heuristic(nextX, nextY, goalX, goalY), nextIndex});
                    }
                }

                if (!reached)
                {
                    return path;
                }

                std::vector<Vec3> points;
                for (int index = goalIndex; index >= 0; index = nodes[static_cast<std::size_t>(index)].parent)
                {
                    const int x = index % inGrid.width;
                    const int y = index / inGrid.width;
                    points.push_back(cellCenter(inGrid, x, y, inQuery.from.z));
                }

                std::reverse(points.begin(), points.end());

                if (!startMoved && !points.empty())
                {
                    points.front() = inQuery.from;
                }

                if (goalExact && !points.empty())
                {
                    points.back() = inQuery.to;
                }

                points = smooth(inGrid, points);

                if (points.size() > 1)
                {
                    const Vec3 flat = points.front() - inQuery.from;
                    if (horizontalLength(flat) <= inGrid.cellSize * 0.5f)
                    {
                        points.erase(points.begin());
                    }
                }

                if (points.size() == 1)
                {
                    points.front().z = inQuery.to.z;
                }
                else
                {
                    const float countPoints = static_cast<float>(points.size() - 1);
                    for (std::size_t index = 0; index < points.size(); ++index)
                    {
                        const float t   = static_cast<float>(index) / countPoints;
                        points[index].z = inQuery.from.z + ((inQuery.to.z - inQuery.from.z) * t);
                    }
                }

                path.points    = std::move(points);
                path.bWasFound = !path.points.empty();

                return path;
            }
        }

        Path find(const Scene& inScene, const Query& inQuery)
        {
            Path path;

            Query query           = inQuery;
            query.cellSize        = std::max(MIN_CELL, query.cellSize);
            query.agentRadius     = std::max(0.0f, query.agentRadius);
            query.agentHalfHeight = std::max(0.5f, query.agentHalfHeight);

            const Vec3 flat = query.to - query.from;
            if (horizontalLength(flat) <= 0.001f)
            {
                path.bWasFound = true;
                path.points.push_back(query.to);

                return path;
            }

            std::vector<Obstacle> obstacles;
            collectObstacles(inScene, query, obstacles);

            if (lineClear(obstacles, query.from, query.to))
            {
                path.bWasFound = true;
                path.points.push_back(query.to);

                return path;
            }

            Grid        grid;
            const float pad = query.agentRadius + query.cellSize;
            fitSpan(query.from.x, query.to.x, pad, query.cellSize, grid.originX, grid.width);
            fitSpan(query.from.y, query.to.y, pad, query.cellSize, grid.originY, grid.height);
            grid.cellSize = query.cellSize;
            grid.blocked.assign(static_cast<std::size_t>(grid.width * grid.height), 0);

            rasterize(grid, obstacles);

            return search(grid, query);
        }
    }
}
