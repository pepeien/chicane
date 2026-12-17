#pragma once

#include "Chicane/Core/Tracer/Zone.hpp"

namespace Chicane
{
    struct TracerScope
    {
    public:
        TracerScope(const TracerScope&)            = delete;
        explicit TracerScope(const TracerLocation* inLocation)
            : m_zone(TracerZone::sBegin(inLocation))
        {}
        ~TracerScope() { TracerZone::sEnd(m_zone); }

    public:
        TracerScope& operator=(const TracerScope&) = delete;

    private:
        TracerZone m_zone;
    };
}
