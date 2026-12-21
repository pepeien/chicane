#pragma once

#include "Chicane/Box/Engine.hpp"
#include "Chicane/Drift/Engine.hpp"
#include "Chicane/Kerb/Engine.hpp"
#include "Chicane/Screech/Engine.hpp"
#include "Chicane/Smoke/Engine.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME InstanceSystems
    {
    public:
        InstanceSystems()
            : smoke(box)
        {}

    public:
        Box::Engine     box;
        Drift::Engine   drift;
        Smoke::Engine   smoke;
        Kerb::Engine    kerb;
        Screech::Engine screech;
    };
}
