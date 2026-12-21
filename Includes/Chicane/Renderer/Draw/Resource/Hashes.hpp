#pragma once

#include <unordered_map>

#include "Chicane/Core/Hash.hpp"

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Draw.hpp"

namespace Chicane
{
    namespace Renderer
    {
        using DrawResourceHashTable = std::unordered_map<Hash::Value, Draw::Id>;
    }
}
