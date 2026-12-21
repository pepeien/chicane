#pragma once

#include <functional>
#include <unordered_map>

#include "Chicane/Core/Reflection/Type/Field/Acessor.hpp"
#include "Chicane/Core/Reflection/Type/Registry.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"

namespace Chicane
{
    namespace Grid
    {
        using ComponentDirective  = std::function<void(const String&)>;
        using ComponentDirectives = std::unordered_map<String, ComponentDirective>;
        using ComponentVariables  = std::unordered_map<String, ReflectionFieldAccessor>;
        using ComponentImportMap  = std::unordered_map<String, const ReflectionTypeInfo*>;
    }
}
