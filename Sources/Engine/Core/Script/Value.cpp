#include "Chicane/Core/Script/Types.hpp"

#include <cstddef>
#include <cstring>
#include <exception>
#include <new>
#include <typeindex>
#include <unordered_set>

#include "Chicane/Core/Reflection/Type/Field/Acessor.hpp"
#include "Chicane/Core/Reflection/Type/Field/Info.hpp"
#include "Chicane/Core/Reflection/Type/Method/Info.hpp"
extern "C" {
#include "lauxlib.h"
#include "lua.h"
}

namespace Chicane
{
    namespace Script
    {
        namespace Types
        {
            struct ValueBox
            {
                const ReflectionTypeInfo* type = nullptr;
            };

            static LivePushAny    sPushAny    = nullptr;
            static LivePushHandle sPushHandle = nullptr;
            static LiveRead       sReadLive   = nullptr;

            void setLive(LivePushAny inPushAny, LivePushHandle inPushHandle, LiveRead inRead)
            {
                sPushAny    = inPushAny;
                sPushHandle = inPushHandle;
                sReadLive   = inRead;
            }

            bool tryPushLive(lua_State* inState, const std::any& inValue)
            {
                return sPushAny && sPushAny(inState, inValue);
            }

            bool tryPushHandle(lua_State* inState, void* inHandle)
            {
                return sPushHandle && sPushHandle(inState, inHandle);
            }

            bool tryReadLive(
                lua_State* inState, int inIndex, const String& inTypeName, std::any& outValue, int& outConsumed
            )
            {
                return sReadLive && sReadLive(inState, inIndex, inTypeName, outValue, outConsumed);
            }

            static String shortNameOf(const String& inName)
            {
                const std::size_t split = inName.lastOf(':');
                if (split == String::npos)
                {
                    return inName;
                }

                return inName.substr(split + 1);
            }

            static bool isIdentityName(const String& inName)
            {
                const String tail = shortNameOf(inName);

                return tail.equals("Object") || tail.equals("Actor") || tail.equals("Component");
            }

            static bool isIdentityType(const ReflectionTypeInfo* inType)
            {
                if (!inType)
                {
                    return false;
                }

                for (const String& name : inType->getNames())
                {
                    if (isIdentityName(name))
                    {
                        return true;
                    }
                }

                return false;
            }

            static const char* metatableOf(const ReflectionTypeInfo* inType)
            {
                if (!inType || inType->getNames().empty())
                {
                    return nullptr;
                }

                return inType->getNames().front().toChar();
            }

            static std::size_t dataOffset()
            {
                constexpr std::size_t header = sizeof(ValueBox);
                constexpr std::size_t align  = alignof(std::max_align_t);

                return (header + align - 1) / align * align;
            }

            static void* dataOf(ValueBox* inBox)
            {
                return reinterpret_cast<char*>(inBox) + dataOffset();
            }

            static int reflectedIndex(lua_State* inState);
            static int reflectedNewIndex(lua_State* inState);
            static int construct(lua_State* inState);
            static ValueBox* testBox(lua_State* inState, int inIndex, const char* inName);

            static int collect(lua_State* inState)
            {
                if (lua_type(inState, 1) != LUA_TUSERDATA)
                {
                    return 0;
                }

                ValueBox* box = static_cast<ValueBox*>(lua_touserdata(inState, 1));
                if (!box)
                {
                    return 0;
                }

                if (box->type && box->type->destroyer)
                {
                    box->type->destroyer(dataOf(box));
                }

                box->type = nullptr;

                return 0;
            }

            static int reflectedToString(lua_State* inState)
            {
                if (lua_type(inState, 1) != LUA_TUSERDATA)
                {
                    lua_pushstring(inState, "");

                    return 1;
                }

                ValueBox* box = static_cast<ValueBox*>(lua_touserdata(inState, 1));
                if (!box || !box->type || !box->type->stringifier)
                {
                    lua_pushstring(inState, box && box->type ? metatableOf(box->type) : "");

                    return 1;
                }

                const String text = box->type->stringifier(dataOf(box));
                lua_pushstring(inState, text.toChar());

                return 1;
            }

            static bool isNumericField(const ReflectionFieldInfo& inField)
            {
                return inField.typeName.equals("float") || inField.typeName.equals("double") ||
                       inField.typeName.equals("int");
            }

            static bool isNumericType(const ReflectionTypeInfo* inType)
            {
                if (!inType || inType->fields.empty())
                {
                    return false;
                }

                for (const ReflectionFieldInfo& field : inType->fields)
                {
                    if (!isNumericField(field))
                    {
                        return false;
                    }
                }

                return true;
            }

            static double readNumeric(
                const ReflectionFieldAccessor& inAccessor, const void* inInstance
            )
            {
                if (inAccessor.isType<float>())
                {
                    return static_cast<double>(inAccessor.get<float>(inInstance));
                }

                if (inAccessor.isType<double>())
                {
                    return inAccessor.get<double>(inInstance);
                }

                if (inAccessor.isType<int>())
                {
                    return static_cast<double>(inAccessor.get<int>(inInstance));
                }

                return 0.0;
            }

            static void writeNumeric(
                const ReflectionFieldAccessor& inAccessor, void* inInstance, double inValue
            )
            {
                if (inAccessor.isType<float>())
                {
                    inAccessor.set<float>(inInstance, static_cast<float>(inValue));

                    return;
                }

                if (inAccessor.isType<double>())
                {
                    inAccessor.set<double>(inInstance, inValue);

                    return;
                }

                if (inAccessor.isType<int>())
                {
                    inAccessor.set<int>(inInstance, static_cast<int>(inValue));
                }
            }

            static int reflectedAdd(lua_State* inState);
            static int reflectedSub(lua_State* inState);
            static int reflectedMul(lua_State* inState);
            static int reflectedUnm(lua_State* inState);
            static int reflectedEq(lua_State* inState);

            static int numericBinary(lua_State* inState, char inOp)
            {
                if (lua_type(inState, 1) != LUA_TUSERDATA)
                {
                    return luaL_error(inState, "invalid arithmetic operand");
                }

                ValueBox* left = static_cast<ValueBox*>(lua_touserdata(inState, 1));
                if (!left || !left->type || !isNumericType(left->type))
                {
                    return luaL_error(inState, "type does not support arithmetic");
                }

                const bool bRightNumber = lua_isnumber(inState, 2) != 0;
                ValueBox*  right        = nullptr;
                if (!bRightNumber)
                {
                    right = testBox(inState, 2, metatableOf(left->type));
                    if (!right || !right->type)
                    {
                        return luaL_error(inState, "invalid arithmetic operand");
                    }
                }

                pushCopy(inState, nullptr, left->type);
                ValueBox* out = static_cast<ValueBox*>(lua_touserdata(inState, -1));
                for (const ReflectionFieldInfo& field : left->type->fields)
                {
                    const ReflectionFieldAccessor accessor = left->type->resolve(field.getName());
                    const double                  a        = readNumeric(accessor, dataOf(left));
                    const double b = bRightNumber ? lua_tonumber(inState, 2) : readNumeric(accessor, dataOf(right));
                    double       result = a;
                    if (inOp == '+')
                    {
                        result = a + b;
                    }

                    if (inOp == '-')
                    {
                        result = a - b;
                    }

                    if (inOp == '*')
                    {
                        result = a * b;
                    }

                    writeNumeric(accessor, dataOf(out), result);
                }

                return 1;
            }

            static int reflectedAdd(lua_State* inState)
            {
                return numericBinary(inState, '+');
            }

            static int reflectedSub(lua_State* inState)
            {
                return numericBinary(inState, '-');
            }

            static int reflectedMul(lua_State* inState)
            {
                return numericBinary(inState, '*');
            }

            static int reflectedUnm(lua_State* inState)
            {
                if (lua_type(inState, 1) != LUA_TUSERDATA)
                {
                    return luaL_error(inState, "invalid arithmetic operand");
                }

                ValueBox* left = static_cast<ValueBox*>(lua_touserdata(inState, 1));
                if (!left || !left->type || !isNumericType(left->type))
                {
                    return luaL_error(inState, "type does not support arithmetic");
                }

                pushCopy(inState, nullptr, left->type);
                ValueBox* out = static_cast<ValueBox*>(lua_touserdata(inState, -1));
                for (const ReflectionFieldInfo& field : left->type->fields)
                {
                    const ReflectionFieldAccessor accessor = left->type->resolve(field.getName());
                    writeNumeric(accessor, dataOf(out), -readNumeric(accessor, dataOf(left)));
                }

                return 1;
            }

            static int reflectedEq(lua_State* inState)
            {
                ValueBox* left  = static_cast<ValueBox*>(lua_touserdata(inState, 1));
                ValueBox* right = left && left->type ? testBox(inState, 2, metatableOf(left->type)) : nullptr;
                if (!left || !left->type || !right || !right->type || !isNumericType(left->type))
                {
                    lua_pushboolean(inState, 0);

                    return 1;
                }

                for (const ReflectionFieldInfo& field : left->type->fields)
                {
                    const ReflectionFieldAccessor accessor = left->type->resolve(field.getName());
                    if (readNumeric(accessor, dataOf(left)) != readNumeric(accessor, dataOf(right)))
                    {
                        lua_pushboolean(inState, 0);

                        return 1;
                    }
                }

                lua_pushboolean(inState, 1);

                return 1;
            }

            static void ensureMetatable(lua_State* inState, const ReflectionTypeInfo* inType)
            {
                const char* inName = metatableOf(inType);
                if (!inName)
                {
                    return;
                }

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
                lua_pushcfunction(inState, collect);
                lua_setfield(inState, -2, "__gc");
                lua_pushcfunction(inState, reflectedToString);
                lua_setfield(inState, -2, "__tostring");
                if (isNumericType(inType))
                {
                    lua_pushcfunction(inState, reflectedAdd);
                    lua_setfield(inState, -2, "__add");
                    lua_pushcfunction(inState, reflectedSub);
                    lua_setfield(inState, -2, "__sub");
                    lua_pushcfunction(inState, reflectedMul);
                    lua_setfield(inState, -2, "__mul");
                    lua_pushcfunction(inState, reflectedUnm);
                    lua_setfield(inState, -2, "__unm");
                    lua_pushcfunction(inState, reflectedEq);
                    lua_setfield(inState, -2, "__eq");
                }

                lua_pop(inState, 1);
            }

            static ValueBox* testBox(lua_State* inState, int inIndex, const char* inName)
            {
                if (!inName)
                {
                    return nullptr;
                }

                return static_cast<ValueBox*>(luaL_testudata(inState, inIndex, inName));
            }

            static int invokeMethod(
                lua_State* inState, const ReflectionTypeMethodInfo* inMethod, void* inInstance, int inCursor
            )
            {
                if (!inMethod)
                {
                    return luaL_error(inState, "reflected method is no longer valid");
                }

                ReflectionTypeMethodInfo::Params params;
                params.reserve(inMethod->paramTypes.size());
                for (std::size_t i = 0; i < inMethod->paramTypes.size(); i++)
                {
                    std::any value;
                    int      consumed = 1;
                    if (!readValue(inState, inCursor, inMethod->paramTypes[i], value, consumed))
                    {
                        return luaL_error(
                            inState,
                            "invalid argument %d for %s",
                            static_cast<int>(i) + 1,
                            inMethod->getName().toChar()
                        );
                    }

                    inCursor += consumed;
                    params.push_back(std::move(value));
                }

                return pushValue(inState, inMethod->invoke(inInstance, params));
            }

            static int callMethod(lua_State* inState)
            {
                ValueBox* box = static_cast<ValueBox*>(lua_touserdata(inState, lua_upvalueindex(1)));
                const ReflectionTypeMethodInfo* method =
                    static_cast<const ReflectionTypeMethodInfo*>(lua_touserdata(inState, lua_upvalueindex(2)));
                if (!box || !box->type || !method)
                {
                    return luaL_error(inState, "reflected method is no longer valid");
                }

                int cursor = 1;
                if (lua_gettop(inState) >= 1 && lua_type(inState, 1) == LUA_TUSERDATA)
                {
                    cursor = 2;
                }

                return invokeMethod(inState, method, dataOf(box), cursor);
            }

            static int callStatic(lua_State* inState)
            {
                const ReflectionTypeMethodInfo* method =
                    static_cast<const ReflectionTypeMethodInfo*>(lua_touserdata(inState, lua_upvalueindex(1)));

                return invokeMethod(inState, method, nullptr, 1);
            }

            static int pushMethod(
                lua_State* inState, int inInstanceIndex, const ReflectionTypeMethodInfo* inMethod
            )
            {
                lua_pushvalue(inState, inInstanceIndex);
                lua_pushlightuserdata(inState, const_cast<ReflectionTypeMethodInfo*>(inMethod));
                lua_pushcclosure(inState, callMethod, 2);

                return 1;
            }

            static int reflectedIndex(lua_State* inState)
            {
                if (lua_type(inState, 1) != LUA_TUSERDATA || lua_type(inState, 2) != LUA_TSTRING)
                {
                    lua_pushnil(inState);

                    return 1;
                }

                ValueBox* box = static_cast<ValueBox*>(lua_touserdata(inState, 1));
                if (!box || !box->type)
                {
                    lua_pushnil(inState);

                    return 1;
                }

                const char* key = lua_tostring(inState, 2);
                if (const ReflectionTypeMethodInfo* method = box->type->findMethod(key))
                {
                    if (!method->bIsStatic)
                    {
                        return pushMethod(inState, 1, method);
                    }
                }

                const ReflectionFieldAccessor accessor = box->type->resolve(key);
                if (pushField(inState, accessor, dataOf(box)))
                {
                    return 1;
                }

                if (accessor.isValid() && accessor.size == sizeof(void*) && accessor.address(dataOf(box)))
                {
                    void* pointee = *reinterpret_cast<void* const*>(accessor.address(dataOf(box)));
                    if (tryPushHandle(inState, pointee))
                    {
                        return 1;
                    }
                }

                lua_pushnil(inState);

                return 1;
            }

            static int reflectedNewIndex(lua_State* inState)
            {
                if (lua_type(inState, 1) != LUA_TUSERDATA || lua_type(inState, 2) != LUA_TSTRING)
                {
                    return luaL_error(inState, "cannot set property");
                }

                ValueBox* box = static_cast<ValueBox*>(lua_touserdata(inState, 1));
                if (!box || !box->type)
                {
                    return luaL_error(inState, "type is not reflected");
                }

                const char*                   key      = lua_tostring(inState, 2);
                const ReflectionFieldAccessor accessor = box->type->resolve(key);
                if (setField(inState, accessor, dataOf(box), 3))
                {
                    return 0;
                }

                if (accessor.isValid() && accessor.size == sizeof(void*) && accessor.address(dataOf(box)))
                {
                    void* value = nullptr;
                    if (!lua_isnoneornil(inState, 3))
                    {
                        std::any live;
                        int      consumed = 1;
                        if (!tryReadLive(inState, 3, accessor.typeName, live, consumed))
                        {
                            return luaL_error(inState, "expected a scene object");
                        }

                        if (void* const* handle = std::any_cast<void*>(&live))
                        {
                            value = *handle;
                        }
                    }

                    *reinterpret_cast<void**>(accessor.address(dataOf(box))) = value;

                    return 0;
                }

                return luaL_error(inState, "unknown property '%s'", key);
            }

            static bool fillFromArgs(
                lua_State* inState, void* inData, const ReflectionTypeInfo* inType, int inFirstArg, int inCount
            )
            {
                if (!inData || !inType || inType->fields.empty())
                {
                    return false;
                }

                if (inCount == 1)
                {
                    bool bAllNumeric = true;
                    for (const ReflectionFieldInfo& field : inType->fields)
                    {
                        if (!field.typeName.equals("float") && !field.typeName.equals("double") &&
                            !field.typeName.equals("int"))
                        {
                            bAllNumeric = false;

                            break;
                        }
                    }

                    if (bAllNumeric && lua_isnumber(inState, inFirstArg))
                    {
                        for (const ReflectionFieldInfo& field : inType->fields)
                        {
                            if (!setField(inState, inType->resolve(field.getName()), inData, inFirstArg))
                            {
                                return false;
                            }
                        }

                        return true;
                    }
                }

                if (inCount != static_cast<int>(inType->fields.size()))
                {
                    return false;
                }

                int cursor = inFirstArg;
                for (const ReflectionFieldInfo& field : inType->fields)
                {
                    if (!setField(inState, inType->resolve(field.getName()), inData, cursor))
                    {
                        return false;
                    }

                    cursor += 1;
                }

                return true;
            }

            static int construct(lua_State* inState)
            {
                const ReflectionTypeInfo* type =
                    static_cast<const ReflectionTypeInfo*>(lua_touserdata(inState, lua_upvalueindex(1)));
                if (!type)
                {
                    return luaL_error(inState, "type is not reflected");
                }

                int first = 1;
                int count = lua_gettop(inState);
                if (count >= 1 && lua_istable(inState, 1))
                {
                    first = 2;
                    count -= 1;
                }

                ReflectionTypeMethodInfo::Params params;
                params.reserve(static_cast<std::size_t>(count));
                bool bAllNumbers = count > 0;
                for (int i = 0; i < count; i++)
                {
                    if (!lua_isnumber(inState, first + i))
                    {
                        bAllNumbers = false;

                        break;
                    }

                    params.emplace_back(static_cast<float>(lua_tonumber(inState, first + i)));
                }

                if (count == 0 || bAllNumbers)
                {
                    for (const ReflectionTypeInfo::Constructor& constructor : type->constructors)
                    {
                        try
                        {
                            void* heap = constructor(
                                count == 0 ? ReflectionTypeMethodInfo::Params {} : params
                            );
                            if (!heap)
                            {
                                continue;
                            }

                            pushCopy(inState, heap, type);
                            if (type->destroyer)
                            {
                                type->destroyer(heap);
                            }

                            ::operator delete(heap);

                            return 1;
                        }
                        catch (const std::exception&)
                        {
                        }
                    }
                }

                pushCopy(inState, nullptr, type);
                if (count == 0)
                {
                    return 1;
                }

                ValueBox* box = static_cast<ValueBox*>(lua_touserdata(inState, -1));
                if (!fillFromArgs(inState, dataOf(box), type, first, count))
                {
                    lua_pop(inState, 1);

                    return luaL_error(inState, "invalid constructor arguments for %s", metatableOf(type));
                }

                return 1;
            }

            static void bindType(lua_State* inState, const ReflectionTypeInfo* inType)
            {
                const char* name = metatableOf(inType);
                if (!name)
                {
                    return;
                }

                ensureMetatable(inState, inType);

                lua_newtable(inState);
                for (const ReflectionTypeMethodInfo& method : inType->methods)
                {
                    if (!method.bIsStatic)
                    {
                        continue;
                    }

                    for (const String& name : method.property.names)
                    {
                        lua_pushlightuserdata(inState, const_cast<ReflectionTypeMethodInfo*>(&method));
                        lua_pushcclosure(inState, callStatic, 1);
                        lua_setfield(inState, -2, name.toChar());
                    }
                }

                lua_newtable(inState);
                lua_pushlightuserdata(inState, const_cast<ReflectionTypeInfo*>(inType));
                lua_pushcclosure(inState, construct, 1);
                lua_setfield(inState, -2, "__call");
                lua_setmetatable(inState, -2);

                const String globalName = shortNameOf(inType->getNames().back());
                lua_setglobal(inState, globalName.toChar());
            }

            void pushCopy(lua_State* inState, const void* inData, const ReflectionTypeInfo* inType)
            {
                const char* name = metatableOf(inType);
                if (!name)
                {
                    lua_pushnil(inState);

                    return;
                }

                ensureMetatable(inState, inType);

                void*     memory = lua_newuserdatauv(inState, dataOffset() + inType->size, 0);
                ValueBox* box    = static_cast<ValueBox*>(memory);
                box->type        = inType;
                void* data       = dataOf(box);
                if (inData && inType->copier)
                {
                    inType->copier(data, inData);
                }
                else if (!inData && inType->defaultConstruct)
                {
                    inType->defaultConstruct(data);
                }
                else if (inData)
                {
                    std::memcpy(data, inData, inType->size);
                }
                else
                {
                    std::memset(data, 0, inType->size);
                }

                luaL_setmetatable(inState, name);
            }

            bool isCopy(lua_State* inState, int inIndex, const ReflectionTypeInfo* inType)
            {
                ValueBox* box = testBox(inState, inIndex, metatableOf(inType));

                return box && box->type == inType;
            }

            bool readCopy(
                lua_State* inState, int inIndex, const ReflectionTypeInfo* inType, void* outData
            )
            {
                ValueBox* box = testBox(inState, inIndex, metatableOf(inType));
                if (!box || !box->type || !outData || !inType)
                {
                    return false;
                }

                if (inType->assigner)
                {
                    inType->assigner(outData, dataOf(box));
                }
                else
                {
                    std::memcpy(outData, dataOf(box), inType->size);
                }

                return true;
            }

            bool packCopy(
                lua_State* inState, int inIndex, const ReflectionTypeInfo* inType, std::any& outValue
            )
            {
                ValueBox* box = testBox(inState, inIndex, metatableOf(inType));
                if (!box || !box->type || !inType || !inType->anyPacker)
                {
                    return false;
                }

                outValue = inType->pack(dataOf(box));

                return true;
            }

            void bind(lua_State* inState)
            {
                ReflectionTypeRegistry&             registry = ReflectionTypeRegistry::sInstance();
                std::unordered_set<std::type_index> seen;
                for (const auto& [name, copy] : registry.getAll())
                {
                    if (!copy.typeIndex.has_value() || !seen.insert(copy.typeIndex.value()).second)
                    {
                        continue;
                    }

                    const ReflectionTypeInfo* type = registry.find(copy.typeIndex.value());
                    if (!type || isIdentityType(type) || !type->copier)
                    {
                        continue;
                    }

                    bindType(inState, type);
                }
            }
        }
    }
}
