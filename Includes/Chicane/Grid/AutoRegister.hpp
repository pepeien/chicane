#pragma once

#include <typeindex>
#include <vector>

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid/AutoRegister/Type.hpp"

namespace Chicane
{
    namespace Grid
    {
        struct CHICANE_GRID AutoRegister
        {
        public:
            AutoRegister(
                std::type_index                     inType,
                const String&                       inTag,
                const FileSystem::Path&             inTemplate,
                const FileSystem::Path&             inStyle   = {},
                const FileSystem::Path&             inScript  = {},
                const std::vector<std::type_index>& inImports = {}
            );

        public:
            static const AutoRegisterType* find(const String& inTag);
            static const AutoRegisterType* find(std::type_index inType);
        };
    }
}
