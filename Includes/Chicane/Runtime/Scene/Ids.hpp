#pragma once

#include <cstdint>
#include <unordered_map>

#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Object.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME SceneIds
    {
    public:
        std::unordered_map<String, Object*>       objects;
        std::unordered_map<String, std::uint32_t> serial;
    };
}
