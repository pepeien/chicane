#pragma once

namespace Chicane
{
    namespace Navigation
    {
        struct Node
        {
        public:
            bool  bIsClosed = false;
            float g         = 0.0f;
            int   parent    = -1;
        };
    }
}
