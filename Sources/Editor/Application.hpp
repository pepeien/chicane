#pragma once

#include <memory>
#include <vector>

#include <Chicane/Core/FileSystem/Path.hpp>
#include <Chicane/Core/Window.hpp>
#include <Chicane/Core/Math/Bounds/2D.hpp>
#include <Chicane/Grid/Component/View.hpp>
#include <Chicane/Runtime/Application.hpp>
#include <Chicane/Runtime/Controller.hpp>
#include <Chicane/Runtime/Instance.hpp>
#include <Chicane/Runtime/Instance/CreateInfo.hpp>
#include <Chicane/Runtime/Scene.hpp>
#include <Chicane/Runtime/Scene/Component/View.hpp>

#include "Editor/Export.hpp"
#include "Editor/Scene.hpp"
#include "Editor/Viewer/Scene.hpp"

namespace Editor
{
    CHICANE_EDITOR_API void attach(const Chicane::InstanceCreateInfo& inCreateInfo = {});
    CHICANE_EDITOR_API void detach();

    class Application : public Chicane::Application
    {
        friend void attach(const Chicane::InstanceCreateInfo& inCreateInfo);
        friend void detach();

    public:
        static Application& sInstance();

    public:
        Application();

    public:
        std::shared_ptr<Chicane::Scene> getHomeScene() const;
        std::shared_ptr<ViewerScene> getViewerScene() const;
        std::shared_ptr<Chicane::Scene> getActiveWorld() const;

        Chicane::Window* getWindow() const;
        std::shared_ptr<Chicane::Grid::View> getView() const;
        Chicane::Bounds2D getViewportRect() const;
        Chicane::CView* getViewportView() const;

        void activateHomeScene();
        void activateViewerScene();
        void bindViewTarget(const std::shared_ptr<Chicane::Scene>& inScene, Chicane::Scene* inWorld = nullptr);

        void possess(const std::shared_ptr<Chicane::Scene>& inScene);

        void attachInternal(const Chicane::InstanceCreateInfo& inCreateInfo);
        void detachInternal();

    private:
        void initController();
        void initScene();
        void initView();
        void initLayers();
        void shutdownLayers();
        void spawnEditorPawn(const std::shared_ptr<Chicane::Scene>& inScene);

    private:
        static Application* s_instance;

        std::unique_ptr<Chicane::Controller> m_controller;
        std::shared_ptr<Chicane::Scene>      m_homeScene;
        std::shared_ptr<ViewerScene>         m_viewerScene;
        bool                                 m_bLayersAdded;
    };
}
