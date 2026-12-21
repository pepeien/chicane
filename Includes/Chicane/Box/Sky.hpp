// .bsky
// <Asset version="1" id="Day" kind="Cube">
//     <Textures>
//         <Texture source="Assets/Engine/Textures/Color/Black.btex">Color_Black</Texture>
//     </Textures>
//     <Model source="Assets/Engine/Models/Sky/Box.bmdl">Body</Model>
// </Asset>

#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset.hpp"
#include "Chicane/Box/Asset/Reference.hpp"
#include "Chicane/Box/Sky/Kind.hpp"
#include "Chicane/Box/Sky/Raw.hpp"
#include "Chicane/Box/Sky/Side.hpp"

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX Sky : public Asset
        {
        public:
            // File
            static constexpr inline const char* EXTENSION = ".bsky";

            // Tag
            static constexpr inline const char* TAG          = "Sky";
            static constexpr inline const char* TEXTURES_TAG = "Textures";

            // Attributes
            static constexpr inline const char* KIND_ATTRIBUTE_NAME = "kind";

            // Values
            static constexpr inline const char* PREVIEW_SOURCE = "Assets/Engine/Skies/Preview.bsky";
            static constexpr inline const char* BOX_SOURCE     = "Assets/Engine/Models/Sky/Box.bmdl";
            static constexpr inline const char* DOME_SOURCE    = "Assets/Engine/Models/Sky/Dome.bmdl";

        public:
            Sky(const FileSystem::Path& inFilepath);

            virtual ~Sky() = default;

        public:
            // Kind
            SkyKind getKind() const;
            void setKind(SkyKind inKind);

            // Texture
            const AssetReference::List& getTextures() const;
            void addTexture(const std::vector<FileSystem::Path>& inFilepaths);
            void addTexture(const FileSystem::Path& inFilepath);
            void addTexture(const String& inSource, const String& inReference);

            // Model
            const AssetReference& getModel() const;
            void setModel(const FileSystem::Path& inFilepath);
            void setModel(const String& inSource, const String& inReference);

        private:
            // Fetch
            void fetchKind();
            void fetchTextures();
            void fetchModel();

        private:
            // Kind
            SkyKind              m_kind;

            // Texture
            AssetReference::List m_textures;

            // Model
            AssetReference       m_model;
        };
    }
}
