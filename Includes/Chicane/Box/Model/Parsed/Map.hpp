#pragma once

#include <unordered_map>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Model/Parsed.hpp"

#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Box
    {
        using ModelParsedMap = std::unordered_map<String, ModelParsed>;
    }
}
