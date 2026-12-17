#pragma once

#include <vector>

#include "Chicane/Core/String.hpp"

#include "Chicane/Renderer.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER Draw
        {
        public:
            using Id            = std::int32_t;
            using Reference     = String;
            using ReferenceList = std::vector<Reference>;

        public:
            bool      bIsVolatile = false;
            static constexpr inline const Id    InvalidId        = -1;
            static constexpr inline const char* InvalidReference = "";
            Id        id          = InvalidId;
            Reference reference   = InvalidReference;
        };
    }
}