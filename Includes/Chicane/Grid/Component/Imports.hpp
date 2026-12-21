#pragma once

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/Types.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Component;

        struct CHICANE_GRID ComponentImports
        {
        public:
            ComponentImportMap types;
            Component*         owner = nullptr;
        };
    }
}
