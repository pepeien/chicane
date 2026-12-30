#include "Chicane/Core/Reflection/Type/Info.hpp"

#include <algorithm>

#include "Chicane/Core/Reflection/Type/Registry.hpp"

namespace Chicane
{
    ReflectionTypeInfo::ReflectionTypeInfo(
        ReflectionProperty  inProperty,
        std::size_t         inSize,
        TypeIdex            inTypeIndex,
        const Constructors& inConstructors,
        const Methods&      inMethods,
        const Fields&       inFields,
        Stringifier         inStringifier,
        AnyStringifier      inAnyStringifier,
        AnyUnpacker         inAnyUnpacker,
        AnyPacker           inAnyPacker,
        Copier              inCopier,
        Assigner            inAssigner,
        Destroyer           inDestroyer,
        DefaultConstruct    inDefaultConstruct
    )
        : property(std::move(inProperty)),
          size(inSize),
          typeIndex(inTypeIndex),
          constructors(std::move(inConstructors)),
          methods(std::move(inMethods)),
          fields(std::move(inFields)),
          stringifier(inStringifier),
          anyStringifier(inAnyStringifier),
          anyUnpacker(std::move(inAnyUnpacker)),
          anyPacker(std::move(inAnyPacker)),
          copier(std::move(inCopier)),
          assigner(std::move(inAssigner)),
          destroyer(std::move(inDestroyer)),
          defaultConstruct(std::move(inDefaultConstruct))
    {}

    ReflectionTypeInfo::ReflectionTypeInfo()
        : property(),
          size(0),
          typeIndex(std::nullopt),
          constructors({}),
          methods({}),
          fields({}),
          stringifier(nullptr),
          anyStringifier(nullptr),
          anyUnpacker(nullptr),
          anyPacker(nullptr),
          copier(nullptr),
          assigner(nullptr),
          destroyer(nullptr),
          defaultConstruct(nullptr)
    {}

    bool ReflectionTypeInfo::containsName(const String& inValue) const
    {
        return property.containsName(inValue);
    }

    const String& ReflectionTypeInfo::getName() const
    {
        return property.getName();
    }

    const ReflectionTypeInfo::Names& ReflectionTypeInfo::getNames() const
    {
        return property.names;
    }

    const String& ReflectionTypeInfo::getGroup() const
    {
        return property.group;
    }

    const String& ReflectionTypeInfo::getDescription() const
    {
        return property.description;
    }

    bool ReflectionTypeInfo::isTransient() const
    {
        return property.isTransient();
    }

    const ReflectionFieldInfo* ReflectionTypeInfo::findField(const String& inName) const
    {
        for (const ReflectionFieldInfo& field : fields)
        {
            if (field.containsName(inName))
            {
                return &field;
            }
        }

        return nullptr;
    }

    const ReflectionTypeMethodInfo* ReflectionTypeInfo::findMethod(const String& inName) const
    {
        for (const ReflectionTypeMethodInfo& method : methods)
        {
            if (method.containsName(inName))
            {
                return &method;
            }
        }

        return nullptr;
    }

    ReflectionFieldAccessor ReflectionTypeInfo::resolve(const String& inAccessor) const
    {
        std::vector<String> parts = inAccessor.split(OBJECT_SEPARATOR);

        if (parts.empty())
        {
            return {};
        }

        const ReflectionTypeInfo*  currentType        = this;
        std::size_t                offset             = 0;
        std::size_t                ptrOffset          = 0;
        bool                       bHasCrossedPointer = false;
        const ReflectionFieldInfo* field              = nullptr;

        for (std::size_t i = 0; i < parts.size(); i++)
        {
            const String&              part         = parts[i];
            const ReflectionFieldInfo* currentField = currentType->findField(part);

            if (!currentField)
            {
                return {};
            }

            const bool bCrossedPointer = static_cast<bool>(bHasCrossedPointer);

            if (bCrossedPointer)
            {
                ptrOffset += currentField->offset;
            }

            if (!bCrossedPointer)
            {
                offset += currentField->offset;
            }

            field = currentField;

            if (i < parts.size() - 1)
            {
                if (!currentField->bIsReflected || !currentField->typeIndex.has_value())
                {
                    return {};
                }

                if (currentField->bIsPointer && !bHasCrossedPointer)
                {
                    bHasCrossedPointer = true;
                }

                currentType = ReflectionTypeRegistry::sInstance().find(currentField->typeIndex.value());

                if (!currentType)
                {
                    return {};
                }
            }
        }

        return {
            offset,
            ptrOffset,
            field->size,
            field->getNames(),
            field->typeName,
            field->typeIndex,
            bHasCrossedPointer,
            field->bIsIterable,
            field->elementIndex,
            field->iterable,
            nullptr,
            field->isTransient()
        };
    }

    const void* ReflectionTypeInfo::unpack(const std::any& inValue) const
    {
        return anyUnpacker ? anyUnpacker(inValue) : nullptr;
    }

    std::any ReflectionTypeInfo::pack(const void* inData) const
    {
        return anyPacker ? anyPacker(inData) : std::any();
    }

    String ReflectionTypeInfo::stringify(const std::any& inValue) const
    {
        if (anyStringifier)
        {
            return anyStringifier(inValue);
        }

        if (!stringifier)
        {
            return {};
        }

        const void* instance = unpack(inValue);

        if (!instance)
        {
            return {};
        }

        return stringifier(instance);
    }
}
