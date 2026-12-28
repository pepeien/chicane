#pragma once

#include <atomic>
#include <memory>
#include <unordered_set>

#include <Chicane/Box.hpp>
#include <Chicane/Core/Event/Subscription.hpp>
#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Core/String.hpp>
#include <Chicane/Grid/View.hpp>
#include <Chicane/Runtime/Controller.hpp>
#include <Chicane/Runtime/Instance/Telemetry.hpp>
#include <Chicane/Runtime/Scene.hpp>
#include <Chicane/Runtime/Scene/Actor.hpp>
#include <Chicane/Runtime/Scene/Object.hpp>

#include "Editor/UI/Component/Attributes/CoordinateSpace.hpp"
#include "Editor/UI/Component/Header/Menu/Item.hpp"
#include "Editor/UI/Component/Outliner/Node.hpp"
#include "Editor/UI/Component/Header.hpp"
#include "Editor/UI/Component/Console.hpp"

namespace Editor
{
    CH_GRID_TYPE(
        Template = "Assets/Editor/UI/Views/Home/Index.grid",
        Style    = "Assets/Editor/UI/Views/Home/Index.decal",
        Alias    = (Editor::HomeView),
        Imports  = [ Editor::Header, Editor::Console ]
    )
    class HomeView : public Chicane::Grid::View
    {
    public:
        static constexpr inline const char* WORKSPACE_VIEWPORT = "viewport";
        static constexpr inline const char* WORKSPACE_ASSETS   = "assets";
        static constexpr inline const char* STATE_ACTIVE       = "active";
        static constexpr inline const char* STATE_IDLE         = "idle";

    public:
        explicit HomeView(Chicane::Box::Engine* inBox);
        ~HomeView() override;

    public:
        void tick(float inDeltaTime) override;

    protected:
        void onTick(float inDeltaTime) override;

    public:
        CH_FUNCTION()
        void onAssetImport();

        CH_FUNCTION()
        void onThemeSwitch(Chicane::String inValue);

        CH_FUNCTION()
        void onItemSelection(Chicane::Object* inItem);

        CH_FUNCTION()
        void onItemToggle(Chicane::Object* inItem);

        CH_FUNCTION()
        void onItemEdit();

        CH_FUNCTION()
        void onItemDelete();

        CH_FUNCTION()
        void onItemIdInput(Chicane::Object* inItem, Chicane::String inValue);

        CH_FUNCTION()
        void onItemIdCommit();

        CH_FUNCTION()
        void onWorkspaceViewport();

        CH_FUNCTION()
        void onWorkspaceAssets();

        CH_FUNCTION()
        void onTrackNew();

        CH_FUNCTION()
        void onTrackOpen();

        CH_FUNCTION()
        void onTrackSave();

        CH_FUNCTION()
        void onTrackSaveAs();

        CH_FUNCTION()
        void onExplorerAssetDrop(Chicane::String inPath);

        CH_FUNCTION()
        void onMinimize();

        CH_FUNCTION()
        void onMaximize();

        CH_FUNCTION()
        void onClose();

        CH_FUNCTION()
        void onViewPreviewClose();

        CH_FUNCTION()
        void onGizmoTranslate();

        CH_FUNCTION()
        void onGizmoRotate();

        CH_FUNCTION()
        void onGizmoScale();

        CH_FUNCTION()
        void onSpawn(Chicane::String inTypeName);

        CH_FUNCTION()
        void onViewportHover();

        CH_FUNCTION()
        void onViewportClick();

        CH_FUNCTION()
        void onViewportFocus();

        CH_FUNCTION()
        void onViewportBlur();

        CH_FUNCTION()
        void onExplorerFolder(Chicane::String inPath);

        CH_FUNCTION()
        void onExplorerAsset(Chicane::String inName);

        CH_FUNCTION()
        void onAttributeCommit(Chicane::String inName, Chicane::String inValue);

    private:
        bool hasSelectedItem() const;
        void watchOutliner();
        void bindController();
        void unbindController();
        void bindInput(Chicane::Controller* inController);
        void requestOutlinerRebuild();
        void flushPendingRebuilds();
        void rebuildOutliner();
        void appendOutlinerNode(
            Chicane::Object* inObject, int inDepth, bool bInIsVisible, std::unordered_set<Chicane::Object*>& outLive
        );
        void expandOutlinerAncestors(Chicane::Object* inItem);
        void syncOutlinerSelection();
        void commitOutlinerEdit(bool bInShouldRebuild = true);
        void setWorkspace(const Chicane::String& inValue);
        void applyGizmo(const Chicane::String& inKind);
        void initMenus();
        void syncMenuChecks();

    public:
        CH_FIELD()
        bool bIsViewportWorkspace;

        CH_FIELD()
        bool bIsAssetsWorkspace;

        CH_FIELD()
        OutlinerNode::List outlinerNodes;

        CH_FIELD()
        Chicane::Object* selectedItem;

        CH_FIELD()
        Chicane::String theme;

        CH_FIELD()
        Chicane::String workspace;

        CH_FIELD()
        Chicane::String viewportTabState;

        CH_FIELD()
        Chicane::String assetsTabState;

        CH_FIELD()
        Chicane::String selectedFolderPath;

        CH_FIELD()
        Chicane::String selectedAssetName;

        CH_FIELD()
        Chicane::String maximizeState;

        CH_FIELD()
        HeaderMenuItem::List menus;

        CH_FIELD()
        bool bIsViewPreviewOpen;

        CH_FIELD()
        Chicane::String orientation;

        CH_FIELD()
        Chicane::String translateState;

        CH_FIELD()
        Chicane::String rotateState;

        CH_FIELD()
        Chicane::String scaleState;

        CH_FIELD()
        CoordinateSpace coordinateSpace;

        CH_FIELD()
        const Chicane::InstanceTelemetry* telemetry;

    private:
        std::atomic<bool>                    m_bIsOutlinerDirty;
        Chicane::String                      m_activeWorkspace;
        std::unordered_set<Chicane::Object*> m_expandedOutlinerItems;
        Chicane::Object*                     m_editingOutlinerItem;
        Chicane::String                      m_outlinerEditId;
        Chicane::Scene*                      m_watchedHomeScene;
        Chicane::Scene*                      m_watchedViewerScene;
        Chicane::SceneActorsSubscription     m_homeActorSubscription;
        Chicane::SceneComponentsSubscription m_homeComponentSubscription;
        Chicane::SceneActorsSubscription     m_viewerActorSubscription;
        Chicane::SceneComponentsSubscription m_viewerComponentSubscription;
        std::uint64_t                        m_homeActorSignature;
        std::uint64_t                        m_homeComponentSignature;
        std::uint64_t                        m_viewerActorSignature;
        std::uint64_t                        m_viewerComponentSignature;
        std::shared_ptr<bool>                m_bIsListening;
        Chicane::ControllerPawnSubscription  m_pawnSubscription;
    };
}
