#pragma once

#include <atomic>
#include <cstdint>

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"

namespace Chicane
{
    class Scene;

    CH_TYPE(Type = (Manual), Alias = (Director))
    class CHICANE_RUNTIME Director
    {
    public:
        enum class Session : std::uint8_t
        {
            Stopped = 0,
            Playing,
            Paused
        };

    public:
        CH_CONSTRUCTOR()
        Director();

        virtual ~Director();

        Scene* getScene() const;
        void setScene(Scene* inScene);

        virtual void play();
        virtual void pause();
        virtual void stop();

        bool isPlaying() const;
        bool isPaused() const;

        String typeName() const;

        virtual String sessionView() const { return String::sEmpty(); }
        virtual void onSessionPresented() {}

    protected:
        virtual void onAttached();

        void commitPlay();
        void commitPause();
        void commitStop();

    private:
        Scene*                   m_scene;
        std::atomic<Session>     m_session;
    };
}
