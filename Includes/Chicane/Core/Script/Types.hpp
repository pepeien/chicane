#pragma once

#include <any>
#include <typeinfo>

#include "Chicane/Core.hpp"
#include "Chicane/Core/Reflection/Type/Field/Acessor.hpp"
#include "Chicane/Core/Reflection/Type/Info.hpp"
#include "Chicane/Core/Reflection/Type/Registry.hpp"
#include "Chicane/Core/String.hpp"

struct lua_State;

namespace Chicane
{
    namespace Script
    {
        namespace Types
        {
            using LivePushAny = bool (*)(lua_State* inState, const std::any& inValue);
            using LivePushHandle = bool (*)(lua_State* inState, void* inHandle);
            using LiveRead = bool (*)(
                lua_State* inState, int inIndex, const String& inTypeName, std::any& outValue, int& outConsumed
            );

            CHICANE_CORE void bind(lua_State* inState);
            CHICANE_CORE void setLive(LivePushAny inPushAny, LivePushHandle inPushHandle, LiveRead inRead);
            CHICANE_CORE bool tryPushLive(lua_State* inState, const std::any& inValue);
            CHICANE_CORE bool tryPushHandle(lua_State* inState, void* inHandle);
            CHICANE_CORE bool tryReadLive(
                lua_State* inState, int inIndex, const String& inTypeName, std::any& outValue, int& outConsumed
            );

            CHICANE_CORE void pushCopy(
                lua_State* inState, const void* inData, const ReflectionTypeInfo* inType
            );
            CHICANE_CORE bool isCopy(lua_State* inState, int inIndex, const ReflectionTypeInfo* inType);
            CHICANE_CORE bool readCopy(
                lua_State* inState, int inIndex, const ReflectionTypeInfo* inType, void* outData
            );
            CHICANE_CORE bool packCopy(
                lua_State* inState, int inIndex, const ReflectionTypeInfo* inType, std::any& outValue
            );

            CHICANE_CORE bool pushField(
                lua_State* inState, const ReflectionFieldAccessor& inAccessor, const void* inInstance
            );
            CHICANE_CORE bool setField(
                lua_State* inState, const ReflectionFieldAccessor& inAccessor, void* inInstance, int inIndex
            );
            CHICANE_CORE int pushValue(lua_State* inState, const std::any& inValue);
            CHICANE_CORE bool readValue(
                lua_State* inState, int inIndex, const String& inTypeName, std::any& outValue, int& outConsumed
            );
            inline bool readValue(
                lua_State* inState, int inIndex, const String& inTypeName, std::any& outValue
            )
            {
                int consumed = 1;

                return readValue(inState, inIndex, inTypeName, outValue, consumed);
            }

            template <typename T>
            void pushValueCopy(lua_State* inState, const T& inValue)
            {
                pushCopy(inState, &inValue, ReflectionTypeRegistry::sInstance().find(typeid(T)));
            }

            template <typename T>
            bool isValueCopy(lua_State* inState, int inIndex)
            {
                return isCopy(inState, inIndex, ReflectionTypeRegistry::sInstance().find(typeid(T)));
            }

            template <typename T>
            T checkValueCopy(lua_State* inState, int inIndex)
            {
                T value {};
                if (!readCopy(inState, inIndex, ReflectionTypeRegistry::sInstance().find(typeid(T)), &value))
                {
                    return T();
                }

                return value;
            }
        }
    }
}
