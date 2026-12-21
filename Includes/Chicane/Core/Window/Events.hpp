#pragma once

#include <cstdint>

#include "Chicane/Core.hpp"
#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Math/Vec.hpp"
#include "Chicane/Core/Window/Backend.hpp"
#include "Chicane/Core/Window/Event.hpp"

namespace Chicane
{
    using WindowEventObservable   = EventObservable<const WindowEvent&>;
    using WindowSizeObservable    = EventObservable<const Vec<2, std::uint32_t>&>;
    using WindowBackendObservable = EventObservable<WindowBackend>;

    struct CHICANE_CORE WindowEvents
    {
    public:
        WindowEventObservable   event;
        WindowSizeObservable    size;
        WindowBackendObservable backend;
    };
}
