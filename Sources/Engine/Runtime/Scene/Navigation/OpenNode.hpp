#pragma once

namespace Chicane
{
    namespace Navigation
    {
        struct OpenNode
        {
        public:
            bool operator>(const OpenNode& inOther) const { return score > inOther.score; }

        public:
            float score = 0.0f;
            int   index = 0;
        };
    }
}
