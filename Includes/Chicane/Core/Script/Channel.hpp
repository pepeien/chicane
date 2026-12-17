#pragma once

#include <functional>
#include <mutex>
#include <unordered_map>

#include "Chicane/Core.hpp"
#include "Chicane/Core/Script/Event.hpp"
#include "Chicane/Core/Script/Queue.hpp"

namespace Chicane
{
    namespace Script
    {
        class CHICANE_CORE Channel
        {
        public:
            using Push = std::function<void(const Event&)>;

        public:
            static Queue& sToView();
            static Queue& sToScene();

            static void setScenePush(void* inInstance, Push inPush);
            static void pushToScene(void* inInstance, const Event& inEvent);
        };
    }
}
