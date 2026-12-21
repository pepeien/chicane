#pragma once

#include <unordered_map>
#include <vector>

#include "Chicane/Core/String.hpp"

#include "Chicane/Drift.hpp"
#include "Chicane/Drift/Clip.hpp"
#include "Chicane/Drift/Player.hpp"

namespace Chicane
{
    namespace Drift
    {
        class CHICANE_DRIFT Queue
        {
        public:
            Queue();

        public:
            // Status
            bool has(const String& inName) const;
            bool isPlaying() const;
            bool isIdle() const;

            // Clip
            void add(const Clip& inClip);
            void remove(const String& inName);
            void clear();
            const Clip* get(const String& inName) const;

            // Playback
            void play(const String& inName);
            void enqueue(const String& inName);
            void stop();
            void tick(float inDeltaTime);
            const String& getPlaying() const;
            Player* getPlayer();
            const Player* getPlayer() const;
            std::vector<float> sample(const String& inTrack) const;

        private:
            // Playback
            void start(const String& inName);
            void advance();

        private:
            // Clip
            std::unordered_map<String, Clip> m_clips;

            // Playback
            std::vector<String>              m_pending;
            String                           m_playing;
            Player                           m_player;
        };
    }
}
