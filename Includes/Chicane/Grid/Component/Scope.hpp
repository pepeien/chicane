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
            static Component* sCurrent();

        public:
            explicit Scope(Component* inComponent);
            ~Scope();

        public:
            Component* previous = nullptr;
        };
    }
}
