#pragma once

#include "Chicane/Core.hpp"
#include "Chicane/Core/Math/Vec.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Color
    {
        // Types
        using Rgb  = Vec<3, std::uint8_t>;
        using Rgba = Vec<4, std::uint8_t>;

        // Keyword
        /*
         * Template 1: "#RRGGBB"
         * Template 2: "#RRGGBBAA"
         */
        static constexpr inline const char  HEX_KEYWORD = '#';
        /*
         * Template 1: "rgb(r,g,b)"
         */
        static constexpr inline const char* RGB_KEYWORD = "rgb";
        /*
         * Template 1: "rgba(r,g,b,a)"
         * Template 2: "rgba(rgb(r,g,b),a)"
         */
        static constexpr inline const char* RGBA_KEYWORD = "rgba";

        // Hex
        static constexpr inline const char* HEX_COLOR_TRANSPARENT = "#00000000";
        static constexpr inline const char* HEX_COLOR_RED         = "#FF0000FF";
        static constexpr inline const char* HEX_COLOR_GREEN       = "#00FF00FF";
        static constexpr inline const char* HEX_COLOR_BLUE        = "#0000FFFF";
        static constexpr inline const char* HEX_COLOR_LIME        = "#00FF80FF";
        static constexpr inline const char* HEX_COLOR_YELLOW      = "#FFFF00FF";
        static constexpr inline const char* HEX_COLOR_ORANGE      = "#FFA500FF";
        static constexpr inline const char* HEX_COLOR_CYAN        = "#00FFFFFF";
        static constexpr inline const char* HEX_COLOR_WHITE       = "#FFFFFFFF";
        static constexpr inline const char* HEX_COLOR_GRAY        = "#808080FF";
        static constexpr inline const char* HEX_COLOR_BLACK       = "#000000FF";

        // Text
        static constexpr inline const char* TEXT_COLOR_TRANSPARENT = "transparent";
        static constexpr inline const char* TEXT_COLOR_RED         = "red";
        static constexpr inline const char* TEXT_COLOR_GREEN       = "green";
        static constexpr inline const char* TEXT_COLOR_BLUE        = "blue";
        static constexpr inline const char* TEXT_COLOR_LIME        = "lime";
        static constexpr inline const char* TEXT_COLOR_YELLOW      = "yellow";
        static constexpr inline const char* TEXT_COLOR_ORANGE      = "orange";
        static constexpr inline const char* TEXT_COLOR_CYAN        = "cyan";
        static constexpr inline const char* TEXT_COLOR_WHITE       = "white";
        static constexpr inline const char* TEXT_COLOR_GRAY        = "gray";
        static constexpr inline const char* TEXT_COLOR_BLACK       = "black";

        // Instances
        static inline const Rgba            Transparent = Rgba(0U, 0U, 0U, 0U);
        static inline const Rgba            Red         = Rgba(255U, 0U, 0U, 255U);
        static inline const Rgba            Green       = Rgba(0U, 255U, 0U, 255U);
        static inline const Rgba            Blue        = Rgba(0U, 0U, 255U, 255U);
        static inline const Rgba            Lime        = Rgba(0U, 255U, 128U, 255U);
        static inline const Rgba            Yellow      = Rgba(255U, 255U, 0U, 255U);
        static inline const Rgba            Orange      = Rgba(255U, 165U, 0U, 255U);
        static inline const Rgba            Cyan        = Rgba(0U, 255U, 255U, 255U);
        static inline const Rgba            White       = Rgba(255U, 255U, 255U, 255U);
        static inline const Rgba            Gray        = Rgba(128U, 128U, 128U, 255U);
        static inline const Rgba            Black       = Rgba(0U, 0U, 0U, 255U);

        CHICANE_CORE bool areEquals(const Rgba& inA, const Rgba& inB);

        CHICANE_CORE bool isVisible(const String& inValue);
        CHICANE_CORE bool isVisible(const Rgba& inValue);

        CHICANE_CORE String normalizeColor(const String& inValue);
        CHICANE_CORE Rgba toRgba(const String& inValue);
    }
}