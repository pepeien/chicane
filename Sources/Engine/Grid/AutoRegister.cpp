#include "Chicane/Grid/AutoRegister.hpp"

#include <unordered_map>

#include "Chicane/Grid/Component/Script.hpp"
#include "Chicane/Grid/Document.hpp"
#include "Chicane/Grid/Style.hpp"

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

        static FileSystem::Path normalizeAssetFilePaths(
            const FileSystem::Path& inValue, const String& inDesiredExtension
        )
        {
            const String extension = inValue.extension().toString();

            if (!extension.endsWith(inDesiredExtension))
            {
                return String::sEmpty();
            }

            return inValue;
        }

        AutoRegister::AutoRegister(
            std::type_index                     inType,
            const String&                       inTag,
            const FileSystem::Path&             inTemplate,
            const FileSystem::Path&             inStyle,
            const FileSystem::Path&             inScript,
            const std::vector<std::type_index>& inImports
        )
        {
            AutoRegisterType info;
            info.type    = inType;
            info.tag     = inTag;
            info.templ   = normalizeAssetFilePaths(inTemplate, Document::EXTENSION);
            info.style   = normalizeAssetFilePaths(inStyle, Style::EXTENSION);
            info.script  = normalizeAssetFilePaths(inScript, ComponentScript::EXTENSION);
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
