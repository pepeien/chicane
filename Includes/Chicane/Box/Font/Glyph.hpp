#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Font/Glyph/Curve.hpp"

#include "Chicane/Core/Math/Vec/Vec2.hpp"
#include "Chicane/Core/Math/Vertex.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Box
    {
        struct CHICANE_BOX FontGlyph
        {
        public:
            static inline const FontGlyph& sEmpty()
            {
                static const FontGlyph result;

                return result;
            }

        public:
            // Identity
            char32_t             code = 0U;
            String               name = "";

            // Metrics
            float                width     = 0.0f;
            float                height    = 0.0f;
            float                advance   = 0.0f;
            float                ascender  = 0.0f;
            float                descender = 0.0f;
            Vec2                 bearing   = Vec2::sZero();

            // Mesh
            Vertex::List         vertices = {};
            Vertex::Indices      indices  = {};

            // Curve
            FontGlyphCurve::List curves    = {};
            Vec2                 boundsMin = Vec2::sZero();
            Vec2                 boundsMax = Vec2::sZero();
        };
    }
}