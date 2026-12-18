#pragma once

#include <atomic>

#include "Chicane/Core/Mailbox.hpp"

#include "Chicane/Runtime/Scene/Event/Hit.hpp"

namespace Chicane
{
    struct SceneEventSink
    {
    public:
        std::atomic<bool>      bIsOpen = true;
        Mailbox<SceneEventHit> hits    = {};
    };
}
