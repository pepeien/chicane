#pragma once

#include <memory>
#include <vector>

#include "Chicane/Renderer.hpp"
#include "Chicane/Renderer/Layer.hpp"

namespace Chicane
{
    namespace Renderer
    {
        using BackendLayerList = std::vector<std::shared_ptr<Layer>>;
    }
}
