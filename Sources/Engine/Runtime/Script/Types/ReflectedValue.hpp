#pragma once

#include <cstddef>
#include <new>
#include <typeinfo>

#include "Chicane/Core/Reflection/Type/Info.hpp"
#include "Chicane/Core/Reflection/Type/Registry.hpp"
#include "Chicane/Core/Script/Types.hpp"
#include "Chicane/Runtime/Script/Types.hpp"

struct lua_State;

extern "C" {
#include "lauxlib.h"
#include "lua.h"
}

namespace Chicane
{
    namespace Types
    {
        static constexpr inline const char* OBJECT_MT   = "Chicane.Runtime.Object";
        static constexpr inline const char* OWNER_FIELD = "__chicane";

        struct ReflectedValueBox
        {
        public:
            void (*destroy)(void*);

        public:
            const ReflectionTypeInfo* type;
        };

        std::size_t reflectedValueDataOffset();
        void* reflectedValueData(ReflectedValueBox* inBox);
        Object* liveObject(lua_State* inState, int inIndex);

        int reflectedIndex(lua_State* inState);

        int reflectedNewIndex(lua_State* inState);

        template <typename T>
        void pushValueCopy(lua_State* inState, const T& inValue)
        {
            Script::Types::pushValueCopy(inState, inValue);
        }

        template <typename T>
        bool isValueCopy(lua_State* inState, int inIndex)
        {
            return Script::Types::isValueCopy<T>(inState, inIndex);
        }

        template <typename T>
        T checkValueCopy(lua_State* inState, int inIndex)
        {
            return Script::Types::checkValueCopy<T>(inState, inIndex);
        }
    }
}
