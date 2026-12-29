#pragma once

#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Core/String.hpp>
#include <Chicane/Grid/Component/Container.hpp>

#include "Editor/UI/Component/Attributes/Group.hpp"
#include "Editor/UI/Component/Attributes/Tab.hpp"
#include "Editor/UI/Component/Asset/Selector.hpp"
#include "Editor/UI/Component/Dock/Header.hpp"
#include "Editor/UI/Component/Vec/Vec3.hpp"

namespace Editor
{
    CH_GRID_TYPE(
        Template = "Assets/Editor/UI/Components/Attributes/Index.grid",
        Style    = "Assets/Editor/UI/Components/Attributes/Index.decal",
        Alias    = (Editor::Attributes),
        Imports  = [ Editor::AttributesTab, Editor::AssetSelector, Editor::DockHeader, Editor::Vec3 ]
    )
    class Attributes : public Chicane::Grid::Container
    {
    public:
        static constexpr inline const char* ON_ATTRIBUTE_COMMIT_ATTRIBUTE = "onAttributeCommit";

    public:
        CH_CONSTRUCTOR()
        Attributes(const Chicane::XmlNode& inNode);

    public:
        CH_FUNCTION()
        void onAttributeCommit(Chicane::String inName, Chicane::String inValue);

        CH_FUNCTION()
        Chicane::String getFieldDescription(Chicane::String inName);

    private:
        const AttributeGroup::List* groups() const;
    };
}
