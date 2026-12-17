#pragma once

#include "Chicane/Runtime/Scene.hpp"
#include "Chicane/Runtime/Scene/Navigation/Path.hpp"
#include "Chicane/Runtime/Scene/Navigation/Query.hpp"

namespace Chicane
{

    namespace Navigation
    {
        CHICANE_RUNTIME Path find(const Scene& inScene, const Query& inQuery);
    }
}
