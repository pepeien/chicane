#pragma once

#include "Chicane/Core/Math/Vec/Vec2.hpp"
#include "Chicane/Core/Math/Vec/Vec3.hpp"
#include "Chicane/Core/Math/Vec/Vec4.hpp"

namespace Chicane
{
    struct CHICANE_CORE Vertex
    {
    public:
        using List      = std::vector<Vertex>;
        using Position  = Vec3;
        using Positions = std::vector<Position>;
        using Index     = std::uint32_t;
        using Indices   = std::vector<Index>;

    public:
        friend inline bool operator==(const Vertex& inLeft, const Vertex& inRight)
        {
            return (
                inLeft.position == inRight.position && inLeft.color == inRight.color && inLeft.uv == inRight.uv &&
                inLeft.normal == inRight.normal && inLeft.tangent == inRight.tangent
            );
        }

    public:
        Vec3 position = Vec3::sZero();
        Vec4 color    = Vec4::sZero();
        Vec2 uv       = Vec2::sZero();
        Vec3 normal   = Vec3::sZero();
        Vec4 tangent  = Vec4::sZero();
    };
}