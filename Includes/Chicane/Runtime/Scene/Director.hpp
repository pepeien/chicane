#pragma once

#include <map>
#include <memory>

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Box/Engine.hpp"
#include "Chicane/Grid/Component/View.hpp"
#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Controller.hpp"
#include "Chicane/Runtime/Scene/Director/Controllers.hpp"

namespace Chicane
{
    class Scene;

    CH_TYPE(Type = (Manual), Alias = (Director))
    class CHICANE_RUNTIME Director
    {
        friend class Scene;

    public:
    public:
        CH_CONSTRUCTOR()
        Director();
        Director(const Director& inOther);
        Director(Director&&) noexcept = default;
        virtual ~Director();

    public:
        Director& operator=(const Director& inOther);
        Director& operator=(Director&&) noexcept = default;

    public:
        virtual void onSessionPresented();
        virtual void load();
        virtual void unload();
        virtual void play();
        virtual void pause();
        virtual void stop();
        virtual String sessionView() const;
        virtual std::unique_ptr<Grid::View> createSessionView(Box::Engine* inBox);

    protected:
        virtual void onAttached();
        virtual void onPlayEnded();

    public:
        bool isPlaying() const;
        bool isPaused() const;
        Scene* getScene() const;
        void setScene(Scene* inScene);
        void endSession();
        Controller* createController(const String& inId);
        Controller* getController(const String& inId) const;
        Controller* controllerFor(const Window* inWindow) const;
        void deleteController(const String& inId);
        String typeName() const;

    protected:
        void commitPlay();
        void commitPause();
        void commitStop();

    private:
        void releaseController();
        void clearControllers();
        DirectorControllerMap detachControllers(String& outOwnedId);
        void attachControllers(DirectorControllerMap inControllers, const String& inOwnedId);

    private:
        // Scene
        Scene*                m_scene;

        // Controller
        String                m_controllerId;
        DirectorControllerMap m_controllers;
    };
}
