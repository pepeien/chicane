#pragma once

#include <cstdlib>

#include "Chicane/Core/String.hpp"

#include "Chicane/Renderer.hpp"

namespace Chicane
{
    namespace Renderer
    {
        struct CHICANE_RENDERER ViewportSettings
        {
        public:
            static constexpr inline const char* PERCENTAGE_UNIT = "%";
            static constexpr inline const char* PIXEL_UNIT      = "px";

            static float parse(const String& inValue, float inParent)
            {
                const String value = inValue.trim();
                if (value.isEmpty())
                {
                    return 0.0f;
                }

                if (value.endsWith(PERCENTAGE_UNIT))
                {
                    const String number = value.substr(0, value.size() - 1);
                    char*        end    = nullptr;
                    return inParent * (static_cast<float>(std::strtod(number.toChar(), &end)) / 100.0f);
                }

                String number = value;
                if (value.endsWith(PIXEL_UNIT))
                {
                    number = value.substr(0, value.size() - 2);
                }

                char* end = nullptr;
                return static_cast<float>(std::strtod(number.toChar(), &end));
            }

        public:
            String width  = "100%";
            String height = "100%";

            String offsetX = "0px";
            String offsetY = "0px";
        };
    }
}
