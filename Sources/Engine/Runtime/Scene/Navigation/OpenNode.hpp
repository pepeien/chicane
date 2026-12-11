#pragma once

namespace Chicane
{
    namespace Navigation
    {
        struct OpenNode
        {
        public:
            float score = 0.0f;
            int   index = 0;

            bool operator>(const OpenNode& inOther) const { return score > inOther.score; }
        };
    }
}
