#pragma once

#include <cstddef>
#include <typeindex>
#include <unordered_map>
#include <vector>

#include "Chicane/Core/Event/Observable.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Actor.hpp"
#include "Chicane/Runtime/Scene/Events/Types.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME SceneActors
    {
    public:
        std::size_t                                              count = 0;
        std::unordered_map<std::type_index, std::vector<Actor*>> items;
        SceneActorsObservable                                    observable;
    };
}
