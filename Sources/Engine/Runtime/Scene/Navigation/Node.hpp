#pragma once

namespace Chicane
{
    namespace Navigation
    {
        struct Node
        {
        public:
            float g      = 0.0f;
            int   parent = -1;
            bool  bIsClosed = false;
        };
    }
}
