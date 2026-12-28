#pragma once

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Template.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct Include
        {
        public:
            FileSystem::Path grid;
            FileSystem::Path decal;
            String           gridXml;

            Template         compiled;
            bool             bCompiled = false;
        };
    }
}
