#pragma once

#include <memory>

#include "Chicane/Core/Window.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME InstanceWindow
    {
    public:
        std::unique_ptr<Window> window;
        Window*                 spawnParent = nullptr;
        WindowSizeSubscription  sizeSubscription;
    };
}
