#pragma once

#include <cstdint>

#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID ComponentHash
        {
        public:
            String        live  = String::sEmpty();
            std::uint64_t value = 0;
        };
    }
}
