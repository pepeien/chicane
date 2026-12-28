#pragma once

#include <vector>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/NodeId.hpp"
#include "Chicane/Grid/Template.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Repeat
        {
        public:
            Template            proto;

            String              variable;
            String              collection;

            std::vector<NodeId> instances;
        };
    }
}
