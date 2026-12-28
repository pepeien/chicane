#pragma once

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/AttrKey.hpp"
#include "Chicane/Grid/WatchSlot.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Watch
        {
        public:
            WatchSlot slot   = WatchSlot::Text;
            AttrKey   key    = 0;

            String    source;
        };
    }
}
