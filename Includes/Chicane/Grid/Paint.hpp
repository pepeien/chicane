#pragma once

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Document.hpp"
#include "Chicane/Grid/Frame.hpp"
#include "Chicane/Grid/Node.hpp"

namespace Chicane
{
    namespace Grid
    {
        CHICANE_GRID bool paint(Document& outDocument, Frame& outFrame, NodeId inRoot);
    }
}
