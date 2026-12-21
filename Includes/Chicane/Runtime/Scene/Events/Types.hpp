#pragma once

#include <vector>

#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Actor.hpp"
#include "Chicane/Runtime/Scene/Component.hpp"

namespace Chicane
{
    using SceneActorsObservable       = EventObservable<std::vector<Actor*>>;
    using SceneActorsSubscription     = EventSubscription<std::vector<Actor*>>;
    using SceneComponentsObservable   = EventObservable<std::vector<Component*>>;
    using SceneComponentsSubscription = EventSubscription<std::vector<Component*>>;
}
