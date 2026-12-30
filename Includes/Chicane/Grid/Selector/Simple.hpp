#pragma once

#include <vector>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct SimpleSelector
        {
        public:
            String              tag;
            String              id;
            std::vector<String> classes;

            bool                bIsHovering = false;
        };
    }
}
