#pragma once

#include "Chicane/Box.hpp"

namespace Chicane
{
    namespace Box
    {
        struct CHICANE_BOX EngineEvents
        {
        public:
            AssetObservable   asset;
            PreviewObservable preview;
        };
    }
}
