#pragma once

#include <vector>

#include "Chicane/Core.hpp"

namespace Chicane
{
    class Window;

    struct CHICANE_CORE WindowHierarchy
    {
    public:
        Window*              parent = nullptr;
        std::vector<Window*> children;
    };
}
