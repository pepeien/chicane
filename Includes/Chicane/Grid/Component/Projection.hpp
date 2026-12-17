#pragma once

#include <vector>

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component.hpp"

namespace Chicane
{
    namespace Grid
    {

        struct CHICANE_GRID Projection
        {

        public:
            explicit Projection(std::vector<Component*>& inChildren);

            ~Projection();

            static std::vector<Component*>* sCurrent();

        public:
            std::vector<Component*>* previous = nullptr;
        };
    }
}
