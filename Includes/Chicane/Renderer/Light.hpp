#pragma once

#include <vector>

#include "Chicane/Core/Math/Vec/Vec3.hpp"
#include "Chicane/Core/View/Projection/Type.hpp"

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Light/Type.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER Light
        {
        public:
            using List = std::vector<Light>;

        public:
            bool               bCanCastShadows = false;
            LightType          type            = LightType::Directional;
            Vec3               color           = Vec3(1.0f);
            float              intensity       = 1.0f;
            float              range           = 50.0f;
            Vec3               translation     = Vec3::sZero();
            Vec3               direction       = Vec3::sForward();
            Vec3               up              = Vec3::sUp();
            float              innerAngle      = 25.0f;
            float              outerAngle      = 40.0f;
            ViewProjectionType projection      = ViewProjectionType::Orthographic;
            float              fieldOfView     = 45.0f;
            float              nearClip        = 0.1f;
            float              farClip         = 1000.0f;
        };
    }
}
