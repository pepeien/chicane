#pragma once

#include <map>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset/Reference.hpp"

#include "Chicane/Core/Texture/Material.hpp"

namespace Chicane
{
    namespace Box
    {
        using MaterialTextureMaps = std::map<TextureMaterial, AssetReference>;
    }
}
