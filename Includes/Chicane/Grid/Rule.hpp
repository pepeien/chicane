#pragma once

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid/Selector.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Rule
        {
        public:
            std::vector<Selector>              selectors;

            std::unordered_map<String, String> properties;
            std::unordered_map<String, String> variables;

            std::uint32_t                      order = 0;
        };
    }
}
