#pragma once

#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Core/String.hpp>
#include <Chicane/Core/Window/Event.hpp>
#include <Chicane/Core/Xml.hpp>
#include <Chicane/Grid/Component/Container.hpp>

#include "Editor/UI/Component/Header/Menu/Item.hpp"
#include "Editor/UI/Component/ViewportSettings.hpp"
#include "Editor/UI/Component/Header/Menu.hpp"

namespace Editor
{
    CH_GRID_TYPE(
        Template = "Assets/Editor/UI/Components/Toolbar/Index.grid",
        Style    = "Assets/Editor/UI/Components/Toolbar/Index.decal",
        Alias    = (Editor::Toolbar),
        Imports  = [ Editor::ViewportSettings, Editor::HeaderMenu ]
    )
    class Toolbar : public Chicane::Grid::Container
    {
    public:
        static constexpr inline const char* ORIENTATION_ATTRIBUTE        = "orientation";
        static constexpr inline const char* TRANSLATE_STATE_ATTRIBUTE    = "translateState";
        static constexpr inline const char* ROTATE_STATE_ATTRIBUTE       = "rotateState";
        static constexpr inline const char* SCALE_STATE_ATTRIBUTE        = "scaleState";
        static constexpr inline const char* ON_TRACK_SAVE_ATTRIBUTE      = "onTrackSave";
        static constexpr inline const char* ON_GIZMO_TRANSLATE_ATTRIBUTE = "onGizmoTranslate";
        static constexpr inline const char* ON_GIZMO_ROTATE_ATTRIBUTE    = "onGizmoRotate";
        static constexpr inline const char* ON_GIZMO_SCALE_ATTRIBUTE     = "onGizmoScale";
        static constexpr inline const char* ON_SPAWN_ATTRIBUTE           = "onSpawn";
        static constexpr inline const char* ADD_ANCHOR_ID                = "toolbarAdd";

    public:
        CH_CONSTRUCTOR()
        Toolbar(const Chicane::XmlNode& inNode);

    public:
        bool onEvent(const Chicane::WindowEvent& inEvent) override;

    protected:
        void onTick(float inDeltaTime) override;

        void onBlur() override;

    public:
        CH_FUNCTION()
        void onTrackSave();

        CH_FUNCTION()
        void onGizmoTranslate();

        CH_FUNCTION()
        void onGizmoRotate();

        CH_FUNCTION()
        void onGizmoScale();

        CH_FUNCTION()
        void onSettingsToggle();

        CH_FUNCTION()
        void closeSettings();

        CH_FUNCTION()
        void onAddToggle();

        CH_FUNCTION()
        void closeAdd();

        CH_FUNCTION()
        void onSpawn(Chicane::String inTypeName);

        CH_FUNCTION()
        void onPlay();

        CH_FUNCTION()
        void onPause();

        CH_FUNCTION()
        void onStop();

    private:
        void initAddMenu();
        void closeAddMenus();

    public:
        CH_FIELD()
        bool bIsSettingsOpen;

        CH_FIELD()
        bool bShouldShowSettingsHint;

        CH_FIELD()
        bool bIsAddOpen;

        CH_FIELD()
        bool bShouldShowAddHint;

        CH_FIELD()
        Chicane::String orientation;

        CH_FIELD()
        Chicane::String translateState;

        CH_FIELD()
        Chicane::String rotateState;

        CH_FIELD()
        Chicane::String scaleState;

        CH_FIELD()
        Chicane::String settingsState;

        CH_FIELD()
        Chicane::String addState;

        CH_FIELD()
        Chicane::String playState;

        CH_FIELD()
        Chicane::String pauseState;

        CH_FIELD()
        Chicane::String stopState;

        CH_FIELD()
        HeaderMenuItem::List menus;

    private:
        bool                 m_bHasPlayCapture = false;
        Chicane::XmlDocument m_playCapture;
    };
}
