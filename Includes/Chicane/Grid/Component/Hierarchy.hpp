#pragma once

#include <vector>

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Component;

        struct CHICANE_GRID ComponentHierarchy
        {
        public:
            Component*              root   = nullptr;
            Component*              parent = nullptr;
            std::vector<Component*> children;
            std::vector<Component*> peripherals;
            std::vector<Component*> paintChildren;
        };
    }
}
