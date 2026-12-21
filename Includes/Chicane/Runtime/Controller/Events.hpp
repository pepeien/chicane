#pragma once

#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    class APawn;

    using ControllerPawnObservable   = EventObservable<APawn*>;
    using ControllerPawnSubscription = EventSubscription<APawn*>;
}
