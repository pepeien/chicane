#pragma once

#include <any>

#include "Chicane/Core/Script/Types.hpp"
#include "Chicane/Core/String.hpp"

struct lua_State;

namespace Chicane
{
    struct ReflectionTypeMethodInfo;

    namespace Types
    {
        int pushReflectedValue(lua_State* inState, const ReflectionTypeMethodInfo& inMethod, const std::any& inValue);
        bool readReflectedValue(
            lua_State* inState, int inIndex, const String& inTypeName, std::any& outValue, int& outConsumed
        );
        bool pushLiveAny(lua_State* inState, const std::any& inValue);
        bool pushLiveHandle(lua_State* inState, void* inHandle);
        bool readLive(
            lua_State* inState, int inIndex, const String& inTypeName, std::any& outValue, int& outConsumed
        );
    }
}
