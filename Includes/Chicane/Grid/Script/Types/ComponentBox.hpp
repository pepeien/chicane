#pragma once

#include "Chicane/Core/Reflection/Type/Info.hpp"
#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component.hpp"

namespace Chicane
{
    namespace Grid
    {

        namespace Types
        {
            struct CHICANE_GRID ComponentBox
            {

            public:
                void*                     instance = nullptr;
                const ReflectionTypeInfo* type     = nullptr;
                Component*                owner    = nullptr;
            };
        }
    }
}
