#include "ReflectedValue.hpp"

#include "Chicane/Core/Script/Handle.hpp"
#include "Chicane/Runtime/Scene/Actor.hpp"
#include "Chicane/Runtime/Scene/Component.hpp"
#include "Chicane/Runtime/Scene/Object.hpp"

#include "Value.hpp"

namespace Chicane
{
    namespace Types
    {
        static int collectValue(lua_State* inState);

        static const char* valueMetatableOf(const ReflectionTypeInfo* inType)
        {
            if (!inType || inType->getNames().empty())
            {
                return nullptr;
            }

            return inType->getNames().front().toChar();
        }

        std::size_t reflectedValueDataOffset()
        {
            constexpr std::size_t header = sizeof(ReflectedValueBox);
            constexpr std::size_t align  = alignof(std::max_align_t);

            return (header + align - 1) / align * align;
        }

        void* reflectedValueData(ReflectedValueBox* inBox)
        {
            return reinterpret_cast<char*>(inBox) + reflectedValueDataOffset();
        }

        static void* sOwnerSentinel()
        {
            static int sentinel = 0;

            return &sentinel;
        }

        static Object* objectFrom(ReflectedValueBox* inBox)
        {
            if (!inBox || inBox->destroy)
            {
                return nullptr;
            }

            Object* object = *static_cast<Object**>(reflectedValueData(inBox));

            if (!object || !Script::Handle::contains(object))
            {
                return nullptr;
            }

            return object;
        }

        static void ensurePointerMetatable(lua_State* inState, const char* inName)
        {
            if (luaL_getmetatable(inState, inName) != LUA_TNIL)
            {
                lua_pop(inState, 1);

                return;
            }

            lua_pop(inState, 1);

            luaL_newmetatable(inState, inName);
            lua_pushcfunction(inState, reflectedIndex);
            lua_setfield(inState, -2, "__index");
            lua_pushcfunction(inState, reflectedNewIndex);
            lua_setfield(inState, -2, "__newindex");
            lua_pushlightuserdata(inState, sOwnerSentinel());
            lua_setfield(inState, -2, OWNER_FIELD);
            lua_pushcfunction(inState, collectValue);
            lua_setfield(inState, -2, "__gc");
            lua_pop(inState, 1);
        }

        Object* liveObject(lua_State* inState, int inIndex)
        {
            if (lua_type(inState, inIndex) != LUA_TUSERDATA || !lua_getmetatable(inState, inIndex))
            {
                return nullptr;
            }

            lua_pushstring(inState, OWNER_FIELD);
            lua_rawget(inState, -2);

            const bool bIsOwned = lua_touserdata(inState, -1) == sOwnerSentinel();

            lua_pop(inState, 2);

            if (!bIsOwned)
            {
                return nullptr;
            }

            return objectFrom(static_cast<ReflectedValueBox*>(lua_touserdata(inState, inIndex)));
        }

        void pushObject(lua_State* inState, Object* inObject)
        {
            if (!inObject)
            {
                lua_pushnil(inState);

                return;
            }

            const ReflectionTypeInfo* type      = ReflectionTypeRegistry::sInstance().find(typeid(*inObject));
            const char*               metatable = valueMetatableOf(type);

            if (!metatable)
            {
                metatable = OBJECT_MT;
            }

            ensurePointerMetatable(inState, metatable);

            void*              memory = lua_newuserdatauv(inState, reflectedValueDataOffset() + sizeof(Object*), 0);
            ReflectedValueBox* box    = static_cast<ReflectedValueBox*>(memory);
            box->type                 = type;
            box->destroy              = nullptr;
            *static_cast<Object**>(reflectedValueData(box)) = inObject;

            luaL_setmetatable(inState, metatable);
        }

        bool isObject(lua_State* inState, int inIndex)
        {
            return liveObject(inState, inIndex) != nullptr;
        }

        Object* checkObject(lua_State* inState, int inIndex)
        {
            Object* object = liveObject(inState, inIndex);

            if (!object)
            {
                luaL_error(
                    inState,
                    lua_type(inState, inIndex) == LUA_TUSERDATA ? "object is no longer valid"
                                                                : "expected a scene object"
                );

                return nullptr;
            }

            return object;
        }

        void pushActor(lua_State* inState, Actor* inActor)
        {
            pushObject(inState, inActor);
        }

        bool isActor(lua_State* inState, int inIndex)
        {
            return dynamic_cast<Actor*>(liveObject(inState, inIndex)) != nullptr;
        }

        Actor* checkActor(lua_State* inState, int inIndex)
        {
            Actor* actor = dynamic_cast<Actor*>(checkObject(inState, inIndex));

            if (!actor)
            {
                luaL_error(inState, "expected Actor");

                return nullptr;
            }

            return actor;
        }

        void pushComponent(lua_State* inState, Component* inComponent)
        {
            pushObject(inState, inComponent);
        }

        bool isComponent(lua_State* inState, int inIndex)
        {
            return dynamic_cast<Component*>(liveObject(inState, inIndex)) != nullptr;
        }

        Component* checkComponent(lua_State* inState, int inIndex)
        {
            Component* component = dynamic_cast<Component*>(checkObject(inState, inIndex));

            if (!component)
            {
                luaL_error(inState, "expected Component");

                return nullptr;
            }

            return component;
        }

        static int collectValue(lua_State* inState)
        {
            if (lua_type(inState, 1) != LUA_TUSERDATA)
            {
                return 0;
            }

            ReflectedValueBox* box = static_cast<ReflectedValueBox*>(lua_touserdata(inState, 1));

            if (!box)
            {
                return 0;
            }

            if (box->destroy)
            {
                box->destroy(reflectedValueData(box));

                box->destroy = nullptr;
            }
            else
            {
                *static_cast<Object**>(reflectedValueData(box)) = nullptr;
            }

            box->type = nullptr;

            return 0;
        }
    }
}
