#pragma once

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component.hpp"

namespace Chicane
{
    namespace Grid
    {

        struct CHICANE_GRID Scope
        {

        public:
            explicit Scope(Component* inComponent);

            ~Scope();

            static Component* sCurrent();

        public:
            Component* previous = nullptr;
        };
    }
}
