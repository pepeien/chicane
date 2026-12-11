#pragma once

#include <vector>

#include "Chicane/Box.hpp"

#include "Chicane/Core/Image.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Box
    {
        struct CHICANE_BOX PreviewUpload
        {
        public:
            String          reference;
            Image::Instance image;
        };
    }
}
