#pragma once

#include <vector>

#include <Chicane/Box/Asset/Type.hpp>
#include <Chicane/Core/FileSystem.hpp>
#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Core/String.hpp>
#include <Chicane/Core/Xml.hpp>
#include <Chicane/Grid/Component/Container.hpp>
#include "Editor/UI/Component/Dock/Header.hpp"

namespace Editor
{
    CH_GRID_TYPE(
        Template = "Assets/Editor/UI/Components/Asset/Manager/Index.grid",
        Style    = "Assets/Editor/UI/Components/Asset/Manager/Index.decal",
        Alias    = (Editor::AssetManager),
        Imports  = [Editor::DockHeader]
    )
    class AssetManager : public Chicane::Grid::Container
    {
    public:
        static constexpr inline const char* SELECTED_FOLDER_ATTRIBUTE = "selectedFolderPath";
        static constexpr inline const char* SELECTED_ASSET_ATTRIBUTE  = "selectedAssetName";

    public:
        CH_CONSTRUCTOR()
        AssetManager(const Chicane::XmlNode& inNode);

    protected:
        void onTick(float inDeltaTime) override;

    public:
        CH_FUNCTION()
        void onCreateTexture();

        CH_FUNCTION()
        void onCreateMaterial();

        CH_FUNCTION()
        void onCreateMesh();

        CH_FUNCTION()
        void onCreateSky();

        CH_FUNCTION()
        void onCreateModel();

        CH_FUNCTION()
        void onCreateSound();

        CH_FUNCTION()
        void onCreateEffect();

        CH_FUNCTION()
        void onSave();

        CH_FUNCTION()
        void onImport();

        CH_FUNCTION()
        void onPreviewShape(Chicane::String inValue);

    private:
        void createAsset(Chicane::Box::AssetType inType, const Chicane::String& inExtension);
        void refreshFromExplorer();
        void syncViewer();
        Chicane::FileSystem::Path selectedAssetPath() const;

    public:
        CH_FIELD()
        bool bHasAsset;

        CH_FIELD()
        bool bIsAssetEmpty;

        CH_FIELD()
        bool bIsMeshAsset;

        CH_FIELD()
        bool bHasStage;

        CH_FIELD()
        bool bHasPreviewShape;

        CH_FIELD()
        Chicane::String previewShape;

        CH_FIELD()
        std::vector<Chicane::String> previewShapes;

        CH_FIELD()
        Chicane::String assetPath;

        CH_FIELD()
        Chicane::String assetId;

        CH_FIELD()
        Chicane::String assetSource;

        CH_FIELD()
        Chicane::String assetType;

        CH_FIELD()
        Chicane::String selectedFolderPath;

        CH_FIELD()
        Chicane::String selectedAssetName;

    private:
        bool            m_bIsEditingSource;
        Chicane::String m_viewerAsset;
    };
}
