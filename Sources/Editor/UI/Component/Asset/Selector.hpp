#pragma once

#include <Chicane/Box/Asset/Type.hpp>
#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Core/String.hpp>
#include <Chicane/Core/Xml.hpp>
#include <Chicane/Grid/Component/Container.hpp>

namespace Editor
{
    CH_GRID_TYPE(
        Template = "Assets/Editor/UI/Components/Asset/Selector/Index.grid",
        Style    = "Assets/Editor/UI/Components/Asset/Selector/Index.decal",
        Alias    = (Editor::AssetSelector)
    )
    class AssetSelector : public Chicane::Grid::Container
    {
    public:
        static constexpr inline const char* VALUE_ATTRIBUTE_NAME    = "value";
        static constexpr inline const char* KIND_ATTRIBUTE_NAME     = "kind";
        static constexpr inline const char* ON_INPUT_ATTRIBUTE_NAME = "onInput";

    public:
        CH_CONSTRUCTOR()
        AssetSelector(const Chicane::XmlNode& inNode);

    protected:
        void onTick(float inDeltaTime) override;

    public:
        CH_FUNCTION()
        void onBrowse();

        CH_FUNCTION()
        void onClear();

    private:
        void refreshFromBinding();
        void applyToBinding();
        void emitInput();
        void refreshPreview();
        Chicane::Box::AssetType assetType() const;
        Chicane::String typeLabel() const;
        Chicane::String typeExtension() const;

    public:
        CH_FIELD()
        bool bHasPreview;

        CH_FIELD()
        bool bIsEmpty;

        CH_FIELD()
        bool bHasValue;

        CH_FIELD()
        Chicane::String value;

        CH_FIELD()
        Chicane::String kind;

        CH_FIELD()
        Chicane::String label;
    };
}
