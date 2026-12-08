#pragma once

#include <atomic>

#include "Chicane/Core/Mailbox.hpp"

#include "Chicane/Runtime/Scene/Event/Hit.hpp"

namespace Chicane
{
    struct SceneEventSink
    {
    public:
        std::atomic<bool>      bOpen = true;
        Mailbox<SceneEventHit> hits  = {};
    };
}
