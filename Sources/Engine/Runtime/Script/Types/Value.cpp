#include "Value.hpp"

#include "ReflectedValue.hpp"

#include <typeindex>
#include <typeinfo>

#include "Chicane/Core/Reflection/Type/Method/Info.hpp"
#include "Chicane/Core/Script/Handle.hpp"
#include "Chicane/Runtime/Scene/Actor.hpp"
#include "Chicane/Runtime/Scene/Component.hpp"
#include "Chicane/Runtime/Scene/Object.hpp"
#include "Chicane/Runtime/Scene/Trace/Request.hpp"
#include "Chicane/Runtime/Scene/Trace/Response.hpp"

namespace Chicane
{
    namespace Types
    {
        static String stripQualifiers(const String& inName)
        {
            String name = inName.trim();
            while (name.startsWith("const "))
            {
                name = name.substr(6).trim();
            }

            while (name.endsWith("&"))
            {
                name = name.substr(0, name.size() - 1).trim();
            }

            return name;
        }

        static String typeTail(const String& inName)
        {
            const std::size_t split = inName.lastOf(':');
            if (split == String::npos)
            {
                return inName;
            }

            return inName.substr(split + 1);
        }

        static bool isObjectTypeName(const String& inName)
        {
            const String tail = typeTail(inName);

            return tail.equals("Object") || tail.equals("Actor") || tail.equals("Component");
        }

        static bool asObject(const std::any& inValue, Object*& outObject)
        {
            if (Object* const* value = std::any_cast<Object*>(&inValue))
            {
                outObject = *value;

                return true;
            }

            if (Actor* const* value = std::any_cast<Actor*>(&inValue))
            {
                outObject = *value;

                return true;
            }

            if (Component* const* value = std::any_cast<Component*>(&inValue))
            {
                outObject = *value;

                return true;
            }

            if (void* const* value = std::any_cast<void*>(&inValue))
            {
                if (!*value)
                {
                    outObject = nullptr;

                    return true;
                }

                if (!Script::Handle::contains(*value))
                {
                    return false;
                }

                outObject = static_cast<Object*>(*value);

                return true;
            }

            return false;
        }

        static bool isObjectElement(const ReflectionFieldIterable& inIterable)
        {
            if (!inIterable.elementIndex.has_value())
            {
                return false;
            }

            const std::type_index element = inIterable.elementIndex.value();

            return element == std::type_index(typeid(Object)) || element == std::type_index(typeid(Actor)) ||
                   element == std::type_index(typeid(Component));
        }

        static bool pushObjectList(
            lua_State* inState, const ReflectionTypeMethodInfo& inMethod, const std::any& inValue
        )
        {
            if (!inMethod.isIterable() || !isObjectElement(inMethod.iterable) || !inMethod.containerResolver)
            {
                return false;
            }

            const ReflectionFieldIterable& iterable = inMethod.iterable;
            if (!iterable.sizeFunction || !iterable.atFunction)
            {
                return false;
            }

            const void* container = inMethod.containerResolver(inValue);
            if (!container)
            {
                return false;
            }

            lua_newtable(inState);

            int index = 1;
            for (std::size_t i = 0; i < iterable.sizeFunction(container); i++)
            {
                Object* element = static_cast<Object*>(const_cast<void*>(iterable.atFunction(container, i)));
                if (!element)
                {
                    continue;
                }

                pushObject(inState, element);
                lua_rawseti(inState, -2, index++);
            }

            return true;
        }

        int pushReflectedValue(lua_State* inState, const ReflectionTypeMethodInfo& inMethod, const std::any& inValue)
        {
            if (!inValue.has_value())
            {
                return 0;
            }

            if (pushObjectList(inState, inMethod, inValue))
            {
                return 1;
            }

            Object* object = nullptr;
            if (asObject(inValue, object))
            {
                const bool bNotHasObject = static_cast<bool>(!object);

                if (bNotHasObject)
                {
                    lua_pushnil(inState);
                }

                if (!bNotHasObject)
                {
                    pushObject(inState, object);
                }

                return 1;
            }

            return Script::Types::pushValue(inState, inValue);
        }

        bool readReflectedValue(
            lua_State* inState, int inIndex, const String& inTypeName, std::any& outValue, int& outConsumed
        )
        {
            const String name = stripQualifiers(inTypeName);

            outConsumed = 1;

            if (name.endsWith("*"))
            {
                const String pointee = stripQualifiers(name.substr(0, name.size() - 1));
                if (!isObjectTypeName(pointee))
                {
                    return false;
                }

                if (lua_isnoneornil(inState, inIndex))
                {
                    outValue = static_cast<void*>(nullptr);

                    return true;
                }

                Object*      object = checkObject(inState, inIndex);
                const String tail   = typeTail(pointee);

                if (tail.equals("Actor"))
                {
                    outValue = static_cast<void*>(dynamic_cast<Actor*>(object));

                    return true;
                }

                if (tail.equals("Component"))
                {
                    outValue = static_cast<void*>(dynamic_cast<Component*>(object));

                    return true;
                }

                outValue = static_cast<void*>(object);

                return true;
            }

            const String tail = typeTail(name);

            if (tail.equals("SceneTraceRequest") || tail.equals("TraceRequest"))
            {
                outValue = checkValueCopy<SceneTraceRequest>(inState, inIndex);

                return true;
            }

            if (tail.equals("SceneTraceResponse") || tail.equals("Trace"))
            {
                outValue = checkValueCopy<SceneTraceResponse>(inState, inIndex);

                return true;
            }

            return Script::Types::readValue(inState, inIndex, inTypeName, outValue, outConsumed);
        }

        bool pushLiveAny(lua_State* inState, const std::any& inValue)
        {
            Object* object = nullptr;
            if (!asObject(inValue, object))
            {
                return false;
            }

            if (!object)
            {
                lua_pushnil(inState);

                return true;
            }

            pushObject(inState, object);

            return true;
        }

        bool pushLiveHandle(lua_State* inState, void* inHandle)
        {
            if (!inHandle)
            {
                lua_pushnil(inState);

                return true;
            }

            if (!Script::Handle::contains(inHandle))
            {
                return false;
            }

            pushObject(inState, static_cast<Object*>(inHandle));

            return true;
        }

        bool readLive(
            lua_State* inState, int inIndex, const String& inTypeName, std::any& outValue, int& outConsumed
        )
        {
            const String name = stripQualifiers(inTypeName);

            outConsumed = 1;

            if (!name.endsWith("*"))
            {
                const String tail = typeTail(name);
                if (!isObjectTypeName(tail) && !isObjectTypeName(name))
                {
                    return false;
                }
            }

            const String pointee = name.endsWith("*") ? stripQualifiers(name.substr(0, name.size() - 1)) : name;
            if (!isObjectTypeName(pointee))
            {
                return false;
            }

            if (lua_isnoneornil(inState, inIndex))
            {
                outValue = static_cast<void*>(nullptr);

                return true;
            }

            Object*      object = checkObject(inState, inIndex);
            const String tail   = typeTail(pointee);

            if (tail.equals("Actor"))
            {
                outValue = static_cast<void*>(dynamic_cast<Actor*>(object));

                return true;
            }

            if (tail.equals("Component"))
            {
                outValue = static_cast<void*>(dynamic_cast<Component*>(object));

                return true;
            }

            outValue = static_cast<void*>(object);

            return true;
        }
    }
}
