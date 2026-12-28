#pragma once

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/AttrKey.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Attr
        {
        public:
            AttrKey key = 0;

            String  value;
        };
    }
}
