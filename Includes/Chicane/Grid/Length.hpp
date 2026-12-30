#pragma once

#include "Chicane/Core/Math/Vec/Vec2.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Size.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Length
        {
        public:
            bool isAuto() const
            {
                return source.isEmpty() || source.equals(
                                               Size::AUTO_KEYWORD,
                                               Size::NONE_KEYWORD,
                                               Size::INHERIT_KEYWORD,
                                               Size::UNSET_KEYWORD,
                                               Size::INITIAL_KEYWORD
                                           );
            }

        public:
            String        source;

            mutable float px       = 0.0f;
            mutable float parent   = 0.0f;
            mutable float font     = 0.0f;
            mutable Vec2  viewport = Vec2::sZero();

            mutable bool  bCached         = false;
            mutable bool  bCachedDefinite = false;
        };

        inline bool operator==(const Length& inLeft, const Length& inRight)
        {
            return inLeft.source == inRight.source;
        }

        CHICANE_GRID Length parseLength(const String& inValue);
        CHICANE_GRID float resolveLength(
            const Length& inLength,
            float         inParent,
            bool          bParentDefinite,
            float         inFontSize,
            const Vec2&   inViewport = Vec2::sZero()
        );
    }
}
