#pragma once

#include "Chicane/Core/Changeable.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID ComponentProperties
        {
        public:
            // Identity
            String                          tag;
            String                          id;

            // Class
            Changeable::ChangesSubscription classListSubscription;
        };
    }
}
