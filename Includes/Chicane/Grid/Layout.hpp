#pragma once

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Document.hpp"
#include "Chicane/Grid/Frame.hpp"
#include "Chicane/Grid/Node.hpp"

namespace Chicane
{
    namespace Box
    {
        struct FontFamily;
    }

    namespace Grid
    {
        CHICANE_GRID void layout(
            Document&                       outDocument,
            Frame&                          outFrame,
            NodeId                          inRoot,
            const Chicane::Box::FontFamily* inFont
        );
    }
}
