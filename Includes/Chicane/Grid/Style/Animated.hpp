#pragma once

#include <array>
#include <bitset>

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Style/Property/Table.hpp"
#include "Chicane/Grid/Style/Transition.hpp"

namespace Chicane
{
    namespace Grid
    {
        using StyleAnimatedValues   = std::array<float, StylePropertyTable::VALUE_COUNT>;
        using StyleAnimatedMask     = std::bitset<StylePropertyTable::COUNT>;
        using StyleTransitionLookup = std::array<const StyleTransition*, StylePropertyTable::COUNT>;
    }
}
