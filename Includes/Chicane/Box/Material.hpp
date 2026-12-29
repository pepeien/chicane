// .bmat
// <Asset version="1" id="Apple">
//     <Albedo source="Assets/Engine/Textures/Color/Gray.btex">Color_Gray</Albedo>
// </Asset>

#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset.hpp"
#include "Chicane/Box/Asset/Reference.hpp"
#include "Chicane/Box/Material/Textures.hpp"

#include "Chicane/Core/Texture/Material.hpp"

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX Material : public Asset
        {
        public:
            // File
            static constexpr inline const char* EXTENSION = ".bmat";

            // Tag
            static constexpr inline const char* TAG = "Material";

            // Values
            static constexpr inline const char* DEFAULT_SOURCE    = "Assets/Engine/Materials/Checkered.bmat";
            static constexpr inline const char* DEFAULT_REFERENCE = "Checkered";
            static constexpr inline const char* GRAY_SOURCE       = "Assets/Engine/Materials/Color/Gray.bmat";
            static constexpr inline const char* GRAY_REFERENCE    = "Color_Gray";

        public:
            static const Material* sGetDefault();

        public:
            Material(const FileSystem::Path& inFilepath);

            virtual ~Material() = default;

        public:
            // Status
            bool isValid() const;
            bool hasTexture(TextureMaterial inType) const;

            // Texture
            const MaterialTextureMaps& getTextures() const;

            const AssetReference& getTexture(TextureMaterial inType = TextureMaterial::Albedo) const;
            void setTexture(TextureMaterial inType, const XmlNode& inNode, const FileSystem::Path& inBase = {});

            void setTexture(TextureMaterial inType, const String& inSource, const String& inReference);
            void setTexture(const String& inSource, const String& inReference);

        private:
            // Texture
            void fetchTextures();

            void saveTextures();

        private:
            // Texture
            MaterialTextureMaps m_textures = {};
        };
    }
}
