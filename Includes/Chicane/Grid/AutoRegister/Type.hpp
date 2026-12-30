#pragma once

#include <typeindex>
#include <vector>

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID AutoRegisterType
        {
        public:
            AutoRegisterType()
                : type(typeid(void))
            {}

        public:
            std::type_index              type;
            String                       tag;
            FileSystem::Path             templ;
            FileSystem::Path             style;
            FileSystem::Path             script;
            std::vector<std::type_index> imports;
        };
    }
}
