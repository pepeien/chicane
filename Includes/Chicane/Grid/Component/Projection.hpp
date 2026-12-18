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
            static std::vector<Component*>* sCurrent();

        public:
            explicit Projection(std::vector<Component*>& inChildren);
            ~Projection();

        public:
            std::vector<Component*>* previous = nullptr;
        };
    }
}
