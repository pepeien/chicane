#pragma once

#include <Chicane/Core/String.hpp>

namespace Editor
{
    struct ConsoleCommand
    {
    public:
        bool            bHasArgument = false;
        Chicane::String name;
        Chicane::String method;
    };
}
