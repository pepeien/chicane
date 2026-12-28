#pragma once

#include <memory>

#include <Chicane/Core/FileSystem/Path.hpp>
#include <Chicane/Core/Math/Bounds/2D.hpp>
#include <Chicane/Core/Window.hpp>
#include <Chicane/Grid/Component/View.hpp>
#include <Chicane/Runtime/Controller.hpp>
#include <Chicane/Runtime/Instance.hpp>
#include <Chicane/Runtime/Scene.hpp>
#include <Chicane/Runtime/Scene/Component/View.hpp>
#include <Chicane/Runtime/Tool.hpp>

#include "Editor/Actor/Character.hpp"
#include "Editor/Export.hpp"
#include "Editor/Viewer/Scene.hpp"

namespace Editor
{
    class CHICANE_EDITOR_API Tool : public Chicane::Tool
    {
    public:
        static constexpr inline const char* ID = "Editor";

    public:
        static Tool* sFind();
        static Tool& sInstance();

    public:
        Tool() = default;

    public:
        void onAttach(Chicane::Instance& inInstance) override;
        void onDetach(Chicane::Instance& inInstance) override;

    public:
        std::shared_ptr<Chicane::Scene> getHomeScene() const;
        std::shared_ptr<ViewerScene> getViewerScene() const;
        std::shared_ptr<Chicane::Scene> getActiveWorld() const;
        Chicane::Controller* getController() const;
        Chicane::Window* getWindow() const;
        std::shared_ptr<Chicane::Grid::View> getView() const;
        Chicane::Bounds2D getViewportRect() const;
        Chicane::CView* getViewportView() const;
        void activateHomeScene();
        void activateViewerScene();
        void bindViewTarget(const std::shared_ptr<Chicane::Scene>& inScene, Chicane::Scene* inWorld = nullptr);
        void possess(const std::shared_ptr<Chicane::Scene>& inScene);

    private:
        void bind(Chicane::Instance& inInstance);
        void adoptHome(const std::shared_ptr<Chicane::Scene>& inScene);
        void ensureViewer();
        void initLayers();
        void shutdownLayers();
        void spawnEditorPawn(const std::shared_ptr<Chicane::Scene>& inScene);
        Character* findEditorPawn(const std::shared_ptr<Chicane::Scene>& inScene) const;
        void activatePawnCameras(const std::shared_ptr<Chicane::Scene>& inScene, Character* inCharacter);

    private:
        bool                               m_bLayersAdded = false;
        std::shared_ptr<Chicane::Scene>    m_homeScene;
        std::shared_ptr<ViewerScene>       m_viewerScene;
        Chicane::InstanceSceneSubscription m_sceneSubscription;
    };
}
