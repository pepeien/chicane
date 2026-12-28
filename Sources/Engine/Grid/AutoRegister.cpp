#include "Chicane/Grid/AutoRegister.hpp"

#include <unordered_map>

#include "Chicane/Grid/Document.hpp"

namespace Chicane
{
    namespace Grid
    {
        static std::unordered_map<String, AutoRegisterType>& typesByTag()
        {
            static std::unordered_map<String, AutoRegisterType> result;
            return result;
        }

        static std::unordered_map<std::type_index, AutoRegisterType>& typesByIndex()
        {
            static std::unordered_map<std::type_index, AutoRegisterType> result;
            return result;
        }

        AutoRegister::AutoRegister(
            std::type_index                     inType,
            const String&                       inTag,
            const FileSystem::Path&             inTemplate,
            const FileSystem::Path&             inStyle,
            const std::vector<std::type_index>& inImports
        )
        {
            AutoRegisterType info;
            info.type    = inType;
            info.tag     = inTag;
            info.templ   = inTemplate;
            info.style   = inStyle;
            info.imports = inImports;

            typesByTag()[inTag]    = info;
            typesByIndex()[inType] = info;

            Document::registerInclude(inTag, inTemplate, inStyle);
        }

        const AutoRegisterType* AutoRegister::find(const String& inTag)
        {
            const auto found = typesByTag().find(inTag);
            if (found == typesByTag().end())
            {
                return nullptr;
            }

            return &found->second;
        }

        const AutoRegisterType* AutoRegister::find(std::type_index inType)
        {
            const auto found = typesByIndex().find(inType);
            if (found == typesByIndex().end())
            {
                return nullptr;
            }

            return &found->second;
        }
    }
}
