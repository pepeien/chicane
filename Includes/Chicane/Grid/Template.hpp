#pragma once

#include <unordered_map>
#include <vector>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Template
        {
        public:
            String                             tag;
            std::unordered_map<String, String> attributes;
            String                             text;

            String                             dirIf;
            String                             dirForVariable;
            String                             dirForCollection;

            std::vector<Template>              children;
        };
    }
}
