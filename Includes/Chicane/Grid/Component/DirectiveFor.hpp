#pragma once

#include <any>
#include <vector>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Component;

        struct CHICANE_GRID DirectiveFor
        {
        public:
            std::vector<Component*> instances;
            String                  variable = String::sEmpty();
            std::any                source;
        };
    }
}
