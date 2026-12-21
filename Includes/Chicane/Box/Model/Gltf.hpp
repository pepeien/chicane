#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Model/Gltf/Scene.hpp"
#include "Chicane/Box/Model/Parsed.hpp"
#include "Chicane/Box/Model/Parsed/Map.hpp"
#include "Chicane/Box/Model/Raw.hpp"

namespace Chicane
{
    namespace Box
    {
        namespace ModelGltf
        {
            CHICANE_BOX Scene parseScene(const ModelRaw& inData);
            CHICANE_BOX ModelParsedMap parse(const ModelRaw& inData);
        }
    }
}
