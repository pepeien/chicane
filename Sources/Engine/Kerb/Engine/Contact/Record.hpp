#pragma once

#include <cstdint>

namespace Chicane
{
    namespace Kerb
    {
        struct ContactRecord
        {
        public:
            std::uint32_t first  = 0;
            std::uint32_t second = 0;
        };
    }
}
