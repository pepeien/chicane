#pragma once

#include "Chicane/Grid/View.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Component;

        CHICANE_GRID View* asView(const Component* inComponent);
    }
}
