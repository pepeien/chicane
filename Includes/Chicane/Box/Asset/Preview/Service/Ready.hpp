#pragma once

#include <memory>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset/Preview.hpp"

#include "Chicane/Core/FileSystem.hpp"

namespace Chicane
{
    namespace Box
    {
        struct CHICANE_BOX PreviewServiceReady
        {
        public:
            FileSystem::Path              path;
            std::unique_ptr<AssetPreview> preview;
        };
    }
}
