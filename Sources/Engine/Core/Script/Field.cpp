#include "Chicane/Core/Script/Types.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "Chicane/Core/Color.hpp"
#include "Chicane/Core/FileSystem/Path.hpp"
#include "Chicane/Core/Reflection/Enum/Registry.hpp"
#include "Chicane/Core/Reflection/Type/Registry.hpp"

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
            static String typeTail(const String& inName)
            {
                const std::size_t split = inName.lastOf(':');

                if (split == String::npos)
                {
                    return inName;
                }

                return inName.substr(split + 1);
            }

            static String stripQualifiers(const String& inName)
            {
                String name = inName.trim();
                while (name.startsWith("const "))
                {
                    name = name.substr(6).trim();
                }

                while (name.endsWith("&") || name.endsWith("*"))
                {
                    name = name.substr(0, name.size() - 1).trim();
                }

                return name;
            }

            static bool typeMatches(const String& inName, const char* inExpected)
            {
                const String name = stripQualifiers(inName);

                return name.equals(inExpected) || typeTail(name).equals(inExpected);
            }

            static bool isIdentityType(const ReflectionTypeInfo* inType)
            {
                if (!inType)
                {
                    return false;
                }

                for (const String& name : inType->getNames())
                {
                    const String tail = typeTail(name);

                    if (tail.equals("Object") || tail.equals("Actor") || tail.equals("Component"))
                    {
                        return true;
                    }
                }

                return false;
            }

            static const ReflectionTypeInfo* findType(const String& inName)
            {
                ReflectionTypeRegistry& registry = ReflectionTypeRegistry::sInstance();
                const String            name     = stripQualifiers(inName);

                if (const ReflectionTypeInfo* type = registry.find(name))
                {
                    return type;
                }

                const String tail = typeTail(name);

                for (const auto& [key, copy] : registry.getAll())
                {
                    if (!typeTail(key).equals(tail) && !copy.containsName(name) && !copy.containsName(tail))
                    {
                        continue;
                    }

                    if (copy.typeIndex.has_value())
                    {
                        return registry.find(copy.typeIndex.value());
                    }
                }

                return nullptr;
            }

            static void pushColorValue(lua_State* inState, const Color::Rgba& inValue)
            {
                std::array<char, 10> hex{};

                std::snprintf(
                    hex.data(),
                    hex.size(),
                    "#%02X%02X%02X%02X",
                    static_cast<unsigned int>(inValue.r),
                    static_cast<unsigned int>(inValue.g),
                    static_cast<unsigned int>(inValue.b),
                    static_cast<unsigned int>(inValue.a)
                );
                lua_pushstring(inState, hex.data());
            }

            static const ReflectionEnumInfo* findEnum(const String& inTypeName)
            {
                ReflectionEnumRegistry& registry = ReflectionEnumRegistry::sInstance();

                if (const ReflectionEnumInfo* bWasFound = registry.find(inTypeName))
                {
                    return bWasFound;
                }

                return registry.find(typeTail(inTypeName));
            }

            static void writeEnum(void* inAddress, std::size_t inSize, int inValue)
            {
                if (!inAddress)
                {
                    return;
                }

                switch (inSize)
                {
                case 1:
                    *static_cast<std::uint8_t*>(inAddress) = static_cast<std::uint8_t>(inValue);

                    break;

                case 2:
                    *static_cast<std::uint16_t*>(inAddress) = static_cast<std::uint16_t>(inValue);

                    break;

                case 4:
                    *static_cast<int*>(inAddress) = inValue;

                    break;

                default:
                    break;
                }
            }

            static bool setEnum(
                const ReflectionFieldAccessor& inAccessor, void* inInstance, lua_State* inState, int inIndex
            )
            {
                const ReflectionEnumInfo* info = findEnum(inAccessor.typeName);

                if (!info)
                {
                    return false;
                }

                int        value       = 0;
                const bool bTypeString = static_cast<bool>(lua_type(inState, inIndex) == LUA_TSTRING);

                if (bTypeString)
                {
                    const String name      = lua_tostring(inState, inIndex);
                    bool         bWasFound = false;

                    for (const ReflectionEnumeratorInfo& enumerator : info->enumerators)
                    {
                        if (!enumerator.name.equals(name) && !typeTail(enumerator.name).equals(name))
                        {
                            continue;
                        }

                        value     = enumerator.value;
                        bWasFound = true;

                        break;
                    }

                    if (!bWasFound)
                    {
                        return false;
                    }
                }

                const bool bIsNumber = !bTypeString && (lua_isnumber(inState, inIndex));

                if (bIsNumber)
                {
                    value = static_cast<int>(lua_tointeger(inState, inIndex));
                }

                if (!bTypeString && !bIsNumber)
                {
                    return false;
                }

                writeEnum(inAccessor.address(inInstance), inAccessor.size, value);

                return true;
            }

            bool pushField(lua_State* inState, const ReflectionFieldAccessor& inAccessor, const void* inInstance)
            {
                if (!inAccessor.isValid() || inAccessor.bIsIterable || !inAccessor.address(inInstance))
                {
                    return false;
                }

                if (inAccessor.isType<bool>())
                {
                    lua_pushboolean(inState, inAccessor.get<bool>(inInstance) ? 1 : 0);

                    return true;
                }

                if (inAccessor.isType<float>())
                {
                    lua_pushnumber(inState, static_cast<lua_Number>(inAccessor.get<float>(inInstance)));

                    return true;
                }

                if (inAccessor.isType<double>())
                {
                    lua_pushnumber(inState, static_cast<lua_Number>(inAccessor.get<double>(inInstance)));

                    return true;
                }

                if (inAccessor.isType<int>())
                {
                    lua_pushinteger(inState, static_cast<lua_Integer>(inAccessor.get<int>(inInstance)));

                    return true;
                }

                if (inAccessor.isType<String>())
                {
                    lua_pushstring(inState, inAccessor.get<String>(inInstance).toChar());

                    return true;
                }

                if (inAccessor.isType<FileSystem::Path>())
                {
                    lua_pushstring(inState, inAccessor.get<FileSystem::Path>(inInstance).toString().toChar());

                    return true;
                }

                if (inAccessor.isType<Color::Rgba>())
                {
                    pushColorValue(inState, inAccessor.get<Color::Rgba>(inInstance));

                    return true;
                }

                if (inAccessor.typeIndex.has_value())
                {
                    const ReflectionTypeInfo* type =
                        ReflectionTypeRegistry::sInstance().find(inAccessor.typeIndex.value());

                    if (type && !isIdentityType(type))
                    {
                        pushCopy(inState, inAccessor.address(inInstance), type);

                        return true;
                    }
                }

                if (findEnum(inAccessor.typeName))
                {
                    lua_pushstring(inState, inAccessor.toString(inInstance).toChar());

                    return true;
                }

                return false;
            }

            bool setField(lua_State* inState, const ReflectionFieldAccessor& inAccessor, void* inInstance, int inIndex)
            {
                if (!inAccessor.isValid() || inAccessor.bIsIterable || !inAccessor.address(inInstance))
                {
                    return false;
                }

                if (setEnum(inAccessor, inInstance, inState, inIndex))
                {
                    return true;
                }

                if (inAccessor.isType<bool>())
                {
                    inAccessor.set<bool>(inInstance, lua_toboolean(inState, inIndex) != 0);

                    return true;
                }

                if (inAccessor.isType<float>())
                {
                    inAccessor.set<float>(inInstance, static_cast<float>(luaL_checknumber(inState, inIndex)));

                    return true;
                }

                if (inAccessor.isType<double>())
                {
                    inAccessor.set<double>(inInstance, static_cast<double>(luaL_checknumber(inState, inIndex)));

                    return true;
                }

                if (inAccessor.isType<int>())
                {
                    inAccessor.set<int>(inInstance, static_cast<int>(luaL_checkinteger(inState, inIndex)));

                    return true;
                }

                if (inAccessor.isType<String>())
                {
                    inAccessor.set<String>(inInstance, luaL_checkstring(inState, inIndex));

                    return true;
                }

                if (inAccessor.isType<FileSystem::Path>())
                {
                    inAccessor.set<FileSystem::Path>(inInstance, FileSystem::Path(luaL_checkstring(inState, inIndex)));

                    return true;
                }

                if (inAccessor.isType<Color::Rgba>())
                {
                    inAccessor.set<Color::Rgba>(inInstance, Color::toRgba(luaL_checkstring(inState, inIndex)));

                    return true;
                }

                if (inAccessor.typeIndex.has_value())
                {
                    const ReflectionTypeInfo* type =
                        ReflectionTypeRegistry::sInstance().find(inAccessor.typeIndex.value());

                    if (type && !isIdentityType(type) &&
                        readCopy(inState, inIndex, type, inAccessor.address(inInstance)))
                    {
                        return true;
                    }
                }

                return false;
            }

            int pushValue(lua_State* inState, const std::any& inValue)
            {
                if (!inValue.has_value())
                {
                    return 0;
                }

                if (tryPushLive(inState, inValue))
                {
                    return 1;
                }

                if (const bool* value = std::any_cast<bool>(&inValue))
                {
                    lua_pushboolean(inState, *value ? 1 : 0);

                    return 1;
                }

                if (const float* value = std::any_cast<float>(&inValue))
                {
                    lua_pushnumber(inState, static_cast<lua_Number>(*value));

                    return 1;
                }

                if (const double* value = std::any_cast<double>(&inValue))
                {
                    lua_pushnumber(inState, static_cast<lua_Number>(*value));

                    return 1;
                }

                if (const int* value = std::any_cast<int>(&inValue))
                {
                    lua_pushinteger(inState, static_cast<lua_Integer>(*value));

                    return 1;
                }

                if (const String* value = std::any_cast<String>(&inValue))
                {
                    lua_pushstring(inState, value->toChar());

                    return 1;
                }

                if (const std::string* value = std::any_cast<std::string>(&inValue))
                {
                    lua_pushstring(inState, value->c_str());

                    return 1;
                }

                if (const FileSystem::Path* value = std::any_cast<FileSystem::Path>(&inValue))
                {
                    lua_pushstring(inState, value->toString().toChar());

                    return 1;
                }

                if (const Color::Rgba* value = std::any_cast<Color::Rgba>(&inValue))
                {
                    pushColorValue(inState, *value);

                    return 1;
                }

                const ReflectionTypeInfo* type = ReflectionTypeRegistry::sInstance().find(inValue.type());
                const void*               data = type ? type->unpack(inValue) : nullptr;

                if (data)
                {
                    pushCopy(inState, data, type);

                    return 1;
                }

                return 0;
            }

            bool readValue(
                lua_State* inState, int inIndex, const String& inTypeName, std::any& outValue, int& outConsumed
            )
            {
                const String name = stripQualifiers(inTypeName);
                outConsumed       = 1;

                if (typeMatches(name, "bool"))
                {
                    outValue = lua_toboolean(inState, inIndex) != 0;

                    return true;
                }

                if (typeMatches(name, "float"))
                {
                    outValue = static_cast<float>(luaL_checknumber(inState, inIndex));

                    return true;
                }

                if (typeMatches(name, "double"))
                {
                    outValue = static_cast<double>(luaL_checknumber(inState, inIndex));

                    return true;
                }

                if (typeMatches(name, "int"))
                {
                    outValue = static_cast<int>(luaL_checkinteger(inState, inIndex));

                    return true;
                }

                if (typeMatches(name, "String") || typeMatches(name, "std::string"))
                {
                    outValue = String(luaL_checkstring(inState, inIndex));

                    return true;
                }

                if (typeMatches(name, "Path") || typeMatches(name, "FileSystem::Path"))
                {
                    outValue = FileSystem::Path(luaL_checkstring(inState, inIndex));

                    return true;
                }

                if (typeMatches(name, "Rgba") || typeMatches(name, "Color::Rgba"))
                {
                    outValue    = Color::toRgba(luaL_checkstring(inState, inIndex));
                    outConsumed = 1;

                    return true;
                }

                if (tryReadLive(inState, inIndex, inTypeName, outValue, outConsumed))
                {
                    return true;
                }

                const ReflectionTypeInfo* type = findType(name);

                if (!type || isIdentityType(type) || !type->anyPacker)
                {
                    return false;
                }

                if (packCopy(inState, inIndex, type, outValue))
                {
                    outConsumed = 1;

                    return true;
                }

                bool bAllNumeric = !type->fields.empty();

                for (const ReflectionFieldInfo& field : type->fields)
                {
                    if (!field.typeName.equals("float") && !field.typeName.equals("double") &&
                        !field.typeName.equals("int"))
                    {
                        bAllNumeric = false;

                        break;
                    }
                }

                if (!bAllNumeric)
                {
                    return false;
                }

                if (lua_isnumber(inState, inIndex) &&
                    lua_isnumber(inState, inIndex + static_cast<int>(type->fields.size()) - 1))
                {
                    std::vector<char> buffer(type->size, 0);

                    if (type->defaultConstruct)
                    {
                        type->defaultConstruct(buffer.data());
                    }

                    for (std::size_t i = 0; i < type->fields.size(); i++)
                    {
                        if (!setField(
                                inState,
                                type->resolve(type->fields.at(i).getName()),
                                buffer.data(),
                                inIndex + static_cast<int>(i)
                            ))
                        {
                            if (type->destroyer)
                            {
                                type->destroyer(buffer.data());
                            }

                            return false;
                        }
                    }

                    outValue    = type->pack(buffer.data());
                    outConsumed = static_cast<int>(type->fields.size());

                    if (type->destroyer)
                    {
                        type->destroyer(buffer.data());
                    }

                    return true;
                }

                return false;
            }
        }
    }
}
