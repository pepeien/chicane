#pragma once

#include <memory>

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Style/File.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID ComponentStyleState
        {
        public:
            // Variables
            StyleFile::Variables       variables;

            // File
            StyleFile*                 file = nullptr;
            std::unique_ptr<StyleFile> styles;
        };
    }
}
