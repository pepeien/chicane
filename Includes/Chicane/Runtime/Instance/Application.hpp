#pragma once

#include <functional>

#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    class Application;

    struct CHICANE_RUNTIME InstanceApplication
    {
    public:
        Application*          application = nullptr;
        String                name        = {};
        std::function<void()> onFrame     = nullptr;
        std::function<void()> onClosed    = nullptr;
    };
}
