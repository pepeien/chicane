#pragma once

#include "Chicane/Core/String.hpp"

namespace Chicane
{
    class Object;

    struct SceneEventToken
    {
    public:
        Object* object = nullptr;
        String  name   = {};
    };
}
