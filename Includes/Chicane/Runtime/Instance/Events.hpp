#pragma once

#include <map>

#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"

#include "Chicane/Grid/Component/View.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Instance/ViewTargetBinding.hpp"
#include "Chicane/Runtime/Scene.hpp"

namespace Chicane
{
    using InstanceSceneObservable   = EventObservable<std::shared_ptr<Scene>>;
    using InstanceSceneSubscription = EventSubscription<std::shared_ptr<Scene>>;
    using InstanceViewObservable    = EventObservable<std::shared_ptr<Grid::View>>;
    using InstanceViewSubscription  = EventSubscription<std::shared_ptr<Grid::View>>;
    using InstanceViewTargetMap     = std::map<String, InstanceViewTargetBinding>;
}
