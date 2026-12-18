#pragma once

#include "Chicane/Core/Math/Vertex.hpp"

#include "Command/Kind.hpp"

namespace Chicane
{
    namespace Renderer
    {
        namespace Debug
        {
            struct TraceCommand
            {
            public:
                bool             bWillExpireOneFrame = false;
                TraceCommandKind kind                = TraceCommandKind::Push;
                Vertex::List     vertices            = {};
                float            duration            = 0.0f;
            };
        }
    }
}
