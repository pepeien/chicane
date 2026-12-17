#pragma once

#include <vector>

#include "Chicane/Core/Math/Vertex.hpp"
#include "Chicane/Core/Time.hpp"

#include "Chicane/Renderer.hpp"

namespace Chicane
{
    namespace Renderer
    {
        namespace Debug
        {
            struct CHICANE_RENDERER Trace
            {
            public:
                using List = std::vector<Trace>;

            public:
                bool         bIsPersistant         = false;
                bool         bWillExpireOneFrame = false;
                static constexpr inline const float DEFAULT_DURATION = 2.0f;
                Vertex::List vertices              = {};
                Time         expireAt              = {};
            };
        }
    }
}
