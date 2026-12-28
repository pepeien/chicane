#pragma once

#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Core/String.hpp>
#include <Chicane/Core/Window/Event.hpp>
#include <Chicane/Grid/Component/Container.hpp>
#include <Chicane/Runtime/Scene/Object.hpp>

#include "Editor/UI/Component/Outliner/Node.hpp"
#include "Editor/UI/Component/Dock/Header.hpp"

namespace Editor
{
    CH_GRID_TYPE(
        Template = "Assets/Editor/UI/Components/Outliner/Index.grid",
        Style    = "Assets/Editor/UI/Components/Outliner/Index.decal",
        Alias    = (Editor::Outliner),
        Imports  = [Editor::DockHeader]
    )
    class Outliner : public Chicane::Grid::Container
    {
    public:
        // Attributes
        static constexpr inline const char* ON_ITEM_SELECTION_ATTRIBUTE = "onItemSelection";
        static constexpr inline const char* ON_ITEM_TOGGLE_ATTRIBUTE    = "onItemToggle";
        static constexpr inline const char* ON_ITEM_EDIT_ATTRIBUTE      = "onItemEdit";
        static constexpr inline const char* ON_ITEM_ID_INPUT_ATTRIBUTE  = "onItemIdInput";
        static constexpr inline const char* ON_ITEM_ID_COMMIT_ATTRIBUTE = "onItemIdCommit";

    public:
        CH_CONSTRUCTOR()
        Outliner(const Chicane::XmlNode& inNode);

    public:
        bool onEvent(const Chicane::WindowEvent& inEvent) override;

        void tick(float inDeltaTime) override;

    public:
        CH_FUNCTION()
        void onItemSelection(Chicane::Object* inItem);

        CH_FUNCTION()
        void onItemToggle(Chicane::Object* inItem);

        CH_FUNCTION()
        void onItemIdInput(Chicane::Object* inItem, Chicane::String inValue);

    public:
        void syncRowSelection();

    private:
        bool isItemBodyAt(const Chicane::Vec2& inLocation) const;
        bool hasEditingNode() const;
        Chicane::Grid::Component* findRenameInput() const;
        void beginRename();
        void commitRename();
        void focusRenameInput();

    private:
        bool m_bShouldFocusRename;
        bool m_bIsRenameFocused;
    };
}
