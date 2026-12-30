#include "Chicane/Core/Reflection/Type/Registry.hpp"

#include <cstring>

namespace Chicane
{

    ReflectionTypeRegistry& ReflectionTypeRegistry::sInstance()
    {
        static ReflectionTypeRegistry result;

        return result;
    }

    ReflectionTypeRegistry::ReflectionTypeRegistry()
        : m_indices({}),
          m_names({})
    {}

    const ReflectionTypeRegistry::Names& ReflectionTypeRegistry::getAll() const
    {
        return m_names;
    }

    const ReflectionTypeInfo* ReflectionTypeRegistry::find(const std::type_info& inValue)
    {
        return find(std::type_index(inValue));
    }

    const ReflectionTypeInfo* ReflectionTypeRegistry::find(std::type_index inValue) const
    {
        const auto found = m_indices.find(inValue);

        if (found != m_indices.end())
        {
            return &found->second;
        }

        for (const auto& [index, type] : m_indices)
        {
            if (std::strcmp(index.name(), inValue.name()) == 0)
            {
                return &type;
            }
        }

        return nullptr;
    }

    const ReflectionTypeInfo* ReflectionTypeRegistry::find(const String& inValue) const
    {
        const auto found = m_names.find(inValue);

        return found != m_names.end() ? &found->second : nullptr;
    }

    void ReflectionTypeRegistry::add(const ReflectionTypeInfo& inValue)
    {
        if (inValue.typeIndex.has_value())
        {
            m_indices[inValue.typeIndex.value()] = inValue;
        }

        for (const String& name : inValue.getNames())
        {
            if (name.isEmpty())
            {
                continue;
            }

            m_names[name] = inValue;
        }
    }
}