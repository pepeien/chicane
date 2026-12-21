#pragma once

#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Event/Slot.hpp"
#include "Chicane/Runtime/Scene/Event/Token.hpp"
#include "Chicane/Runtime/Scene/Object.hpp"

namespace Chicane
{
    struct SceneEventSink;

    struct CHICANE_RUNTIME SceneEvents
    {
    public:
        std::uint64_t                                                                        next = 1;
        std::unordered_map<std::uint64_t, SceneEventToken>                                   tokens;
        std::unordered_map<Object*, std::unordered_map<String, std::vector<SceneEventSlot>>> listeners;
        std::unordered_map<String, std::vector<Object*>>                                     names;
        std::shared_ptr<SceneEventSink>                                                      sink;
    };
}
