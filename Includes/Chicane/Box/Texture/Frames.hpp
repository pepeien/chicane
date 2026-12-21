#pragma once

#include <memory>
#include <vector>

#include "Chicane/Box.hpp"

#include "Chicane/Core/Image.hpp"

namespace Chicane
{
    namespace Box
    {
        struct CHICANE_BOX TextureFrames
        {
        public:
            std::vector<Image::Instance>                images;
            std::vector<int>                            delays;
            std::vector<std::shared_ptr<ImageMipChain>> chains;
        };
    }
}
