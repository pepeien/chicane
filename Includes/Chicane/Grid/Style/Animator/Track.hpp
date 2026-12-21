#pragma once

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Style/Property/Id.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID StyleAnimatorTrack
        {
        public:
            // Property
            StylePropertyId id = StylePropertyId::Count;

            // Track
            String          name = String::sEmpty();
        };
    }
}
