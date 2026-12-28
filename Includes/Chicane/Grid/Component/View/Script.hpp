#pragma once

#include "Chicane/Box/Engine.hpp"
#include "Chicane/Core/Script/Bus.hpp"
#include "Chicane/Core/Script/Queue.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    class Instance;

    namespace Grid
    {
        struct CHICANE_GRID ViewScript
        {
        public:
            Script::Bus           bus;
            Script::Queue         fromScene;
            Chicane::Box::Engine* box      = nullptr;
            Instance*             instance = nullptr;
        };
    }
}
