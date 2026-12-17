#pragma once

#include <cstdint>

#include "Chicane/Runtime/Scene.hpp"
#include "Chicane/Runtime/Scene/Component/View.hpp"

namespace Chicane
{

    struct CHICANE_RUNTIME InstanceViewTargetBinding
    {

    public:
        CView*        view   = nullptr;
        Scene*        world  = nullptr;
        std::uint32_t width  = 0;
        std::uint32_t height = 0;
    };
}
