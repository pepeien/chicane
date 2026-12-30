#pragma once

#include <functional>
#include <vector>

#include "Chicane/Core/Math/Vec/Vec2.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Size/Direction.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID Size
        {
        public:
            using TextParser = std::function<String(const String&)>;

        public:
            // Keywords
            static constexpr inline const char*   AUTO_KEYWORD    = "auto";
            static constexpr inline const char*   NONE_KEYWORD    = "none";
            static constexpr inline const char*   INHERIT_KEYWORD = "inherit";
            static constexpr inline const char*   UNSET_KEYWORD   = "unset";
            static constexpr inline const char*   INITIAL_KEYWORD = "initial";

            // Unit
            static constexpr inline const char*   PIXEL_UNIT           = "px";
            static constexpr inline const char*   EM_UNIT              = "em";
            static constexpr inline const char*   REM_UNIT             = "rem";
            static constexpr inline const char*   PERCENTAGE_UNIT      = "%";
            static constexpr inline const char*   VIEWPORT_HEIGHT_UNIT = "vh";
            static constexpr inline const char*   VIEWPORT_WIDTH_UNIT  = "vw";
            static constexpr inline const float   ROOT_FONT_SIZE       = 16.0f;
            static constexpr inline const char*   MILLISECOND_UNIT     = "ms";
            static constexpr inline const char*   SECOND_UNIT          = "s";

            // Function
            static constexpr inline const char    FUNCTION_PARAMS_OPENING   = '(';
            static constexpr inline const char    FUNCTION_PARAMS_SEPARATOR = ',';
            static constexpr inline const char    FUNCTION_PARAMS_CLOSING   = ')';

            // Calculation
            static constexpr inline const char*   CALCULATION_KEYWORD      = "calc";
            static constexpr inline const char    CALCULATION_OPERATOR_SUM = '+';
            static constexpr inline const char    CALCULATION_OPERATOR_SUB = '-';
            static constexpr inline const char    CALCULATION_OPERATOR_MUL = '*';
            static constexpr inline const char    CALCULATION_OPERATOR_DIV = '/';
            static inline const std::vector<char> CALCULATION_OPERATORS    = {
                CALCULATION_OPERATOR_SUM, CALCULATION_OPERATOR_SUB, CALCULATION_OPERATOR_MUL, CALCULATION_OPERATOR_DIV
            };

        public:
            void setIsAsobute(bool bInIsAbsolute);
            void setFontSize(float inValue);
            void setRootFontSize(float inValue);
            void setRoot(const Vec2& inValue);
            void setParent(const Vec2& inValue);
            void setTextParser(TextParser inValue);

            float parse(const String& inValue, SizeDirection inDirection) const;

        private:
            String parseText(const String& inValue) const;
            float parseToken(const String& inValue, SizeDirection inDirection) const;

            String extractCalculationBody(const String& inValue) const;
            float parseCalculation(const String& inValue, SizeDirection inDirection) const;
            float parseExpression(const String& inValue, SizeDirection inDirection) const;

            float parseEM(const String& inValue) const;
            float parseEM(float inValue) const;
            float parseREM(const String& inValue) const;
            float parseREM(float inValue) const;
            float parsePercentage(const String& inValue, SizeDirection inDirection) const;
            float parsePercentage(float inValue, SizeDirection inDirection) const;
            float parseViewportHeight(const String& inValue) const;
            float parseViewportHeight(float inValue) const;
            float parseViewportWidth(const String& inValue) const;
            float parseViewportWidth(float inValue) const;
            float parsePixel(const String& inValue) const;

            float parseNumberUnit(const String& inValue, const String& inUnit) const;
            float parseNumber(const String& inValue) const;

        private:
            bool       m_bIsAbsolute = false;

            float      m_fontSize     = 0.0f;
            float      m_rootFontSize = ROOT_FONT_SIZE;

            Vec2       m_root   = Vec2::sZero();
            Vec2       m_parent = Vec2::sZero();

            TextParser m_textParser = nullptr;
        };
    }
}
