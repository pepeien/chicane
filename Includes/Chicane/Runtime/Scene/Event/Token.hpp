#pragma once

#include "Chicane/Core/String.hpp"
#include "Chicane/Runtime/Scene/Object.hpp"

namespace Chicane
{

    struct SceneEventToken
    {

    public:
        Object* object = nullptr;
        String  name   = {};
    };
}
