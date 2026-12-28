#pragma once

#include "Chicane/Core/Color.hpp"
#include "Chicane/Grid/Size.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Window/Cursor.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/DisplayType.hpp"
#include "Chicane/Grid/Edges.hpp"
#include "Chicane/Grid/FlexDirection.hpp"
#include "Chicane/Grid/Length.hpp"
#include "Chicane/Grid/Node.hpp"
#include "Chicane/Grid/Overflow.hpp"
#include "Chicane/Grid/Position.hpp"
#include "Chicane/Grid/Program.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Document;
        class Frame;

        struct Computed
        {
        public:
            Display       display               = Display::Block;
            FlexDirection flexDirection         = FlexDirection::Column;
            Position      position              = Position::Relative;
            Overflow      overflow              = Overflow::Visible;

            Length        width;
            Length        height;
            Length        top;
            Length        right;
            Length        bottom;
            Length        left;

            float         flexGrow              = 0.0f;
            Length        gapX;
            Length        gapY;

            Edges         padding;
            Edges         margin;

            Color::Rgba   color                 = Color::Rgba(255, 255, 255, 255);
            Color::Rgba   background            = Color::Rgba(0, 0, 0, 0);

            float         borderTop             = 0.0f;
            float         borderRight           = 0.0f;
            float         borderBottom          = 0.0f;
            float         borderLeft            = 0.0f;
            Color::Rgba   borderColorTop        = Color::Rgba(0, 0, 0, 0);
            Color::Rgba   borderColorRight      = Color::Rgba(0, 0, 0, 0);
            Color::Rgba   borderColorBottom     = Color::Rgba(0, 0, 0, 0);
            Color::Rgba   borderColorLeft       = Color::Rgba(0, 0, 0, 0);

            float         fontSize              = Size::ROOT_FONT_SIZE;
            String        fontFamily;

            int           zIndex                = 0;
            float         backdropBlur          = 0.0f;
            float         opacity               = 1.0f;

            String        animationName;
            float         animationDuration     = 0.0f;
            float         animationDelay        = 0.0f;
            int           animationIterations   = 1;
            bool          bAnimationForwards    = false;

            String        transitionProperty;
            float         transitionDuration    = 0.0f;

            WindowCursor  cursor                = WindowCursor::Default;
            bool          bEscape               = false;
        };

        inline bool operator==(const Computed& inLeft, const Computed& inRight)
        {
            return inLeft.display == inRight.display && inLeft.flexDirection == inRight.flexDirection &&
                   inLeft.position == inRight.position && inLeft.overflow == inRight.overflow &&
                   inLeft.width == inRight.width && inLeft.height == inRight.height && inLeft.top == inRight.top &&
                   inLeft.right == inRight.right && inLeft.bottom == inRight.bottom && inLeft.left == inRight.left &&
                   inLeft.flexGrow == inRight.flexGrow && inLeft.gapX == inRight.gapX && inLeft.gapY == inRight.gapY &&
                   inLeft.padding == inRight.padding && inLeft.margin == inRight.margin &&
                   inLeft.color == inRight.color && inLeft.background == inRight.background &&
                   inLeft.borderTop == inRight.borderTop && inLeft.borderRight == inRight.borderRight &&
                   inLeft.borderBottom == inRight.borderBottom && inLeft.borderLeft == inRight.borderLeft &&
                   inLeft.borderColorTop == inRight.borderColorTop &&
                   inLeft.borderColorRight == inRight.borderColorRight &&
                   inLeft.borderColorBottom == inRight.borderColorBottom &&
                   inLeft.borderColorLeft == inRight.borderColorLeft &&
                   inLeft.fontSize == inRight.fontSize && inLeft.fontFamily == inRight.fontFamily &&
                   inLeft.zIndex == inRight.zIndex && inLeft.backdropBlur == inRight.backdropBlur &&
                   inLeft.opacity == inRight.opacity && inLeft.animationName == inRight.animationName &&
                   inLeft.animationDuration == inRight.animationDuration &&
                   inLeft.bAnimationForwards == inRight.bAnimationForwards &&
                   inLeft.transitionProperty == inRight.transitionProperty &&
                   inLeft.transitionDuration == inRight.transitionDuration && inLeft.cursor == inRight.cursor &&
                   inLeft.bEscape == inRight.bEscape;
        }

        CHICANE_GRID void restyle(Document& outDocument, Frame& outFrame, const Program& inProgram, NodeId inRoot);
        CHICANE_GRID bool animate(Frame& outFrame, const Program& inProgram, NodeId inRoot, float inDelta);
    }
}
