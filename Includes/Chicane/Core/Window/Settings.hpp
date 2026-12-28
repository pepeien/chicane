#pragma once

#include <cstdint>

#include "Chicane/Core.hpp"
#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Math/Vec.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Window/Backend.hpp"
#include "Chicane/Core/Window/Type.hpp"

namespace Chicane
{
    struct CHICANE_CORE WindowSettings
    {
    public:
        static constexpr std::uint32_t DEFAULT_DISPLAY = ~0u;

        bool                           bIsHidden = false;
        bool                           bIsChild  = false;
        Vec<2, std::uint32_t>          size      = Vec<2, std::uint32_t>(0);
        Vec<2, std::uint32_t>          position  = Vec<2, std::uint32_t>(0);
        String                         title     = "";
        FileSystem::Path               icon      = "";
        std::uint32_t                  display   = DEFAULT_DISPLAY;
        WindowType                     type      = WindowType::Windowed;
        WindowBackend                  backend   = WindowBackend::Undefined;
    };
}