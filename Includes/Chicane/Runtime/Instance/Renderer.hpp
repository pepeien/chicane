#pragma once

#include <atomic>
#include <cstdint>
#include <memory>

#include "Chicane/Renderer/Instance.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    struct CHICANE_RUNTIME InstanceRenderer
    {
    public:
        std::unique_ptr<Renderer::Instance> instance;
        std::atomic<std::uint16_t>          featureFlags{0};
        std::atomic<std::uint32_t>          width{0};
        std::atomic<std::uint32_t>          height{0};
    };
}
