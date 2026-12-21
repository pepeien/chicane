#pragma once

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/Types.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID ComponentModifier
        {
        public:
            // Directive
            ComponentDirectives directives;

            // Resolved
            String              resolvedIf  = String::sEmpty();
            String              resolvedFor = String::sEmpty();
        };
    }
}
