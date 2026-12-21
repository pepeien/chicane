#pragma once

#include "Chicane/Box.hpp"

#include "Chicane/Core/Image.hpp"
#include "Chicane/Core/Image/Vendor.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Box
    {
        namespace TextureGltf
        {
            struct CHICANE_BOX Entry
            {
            public:
                // Identity
                String      id;

                // Vendor
                ImageVendor vendor = ImageVendor::Undefined;

                // Data
                Image::Raw  data = {};
            };
        }
    }
}
