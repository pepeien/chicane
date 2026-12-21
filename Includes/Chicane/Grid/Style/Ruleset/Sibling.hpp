#pragma once

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Style/Ruleset/Sibling/Flags.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID StyleSiblingSelector
        {
        public:
            // Flags
            StyleSiblingFlags flags = StyleSiblingFlags::None;

            // Range
            int               step   = 0;
            int               offset = 1;
        };
    }
}
