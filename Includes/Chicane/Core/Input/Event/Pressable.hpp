#pragma once

#include <algorithm>
#include <functional>
#include <mutex>
#include <vector>
#include <unordered_map>

#include "Chicane/Core.hpp"
#include "Chicane/Core/Input/Event/Events.hpp"
#include "Chicane/Core/Input/Event/Pressable/Pressed.hpp"
#include "Chicane/Core/Input/Status.hpp"

namespace Chicane
{
    namespace Input
    {
        template <typename B>
        struct PressableEvents
        {
        public:
            using Events = std::unordered_map<B, std::unordered_map<Status, std::vector<std::function<void()>>>>;

        public:
            inline PressableEvents()
                : m_pressed({}),
                  m_events({})
            {}

        public:
            inline void bind(B inButton, Status inStatus, std::function<void()> inExec)
            {
                std::lock_guard<std::mutex> lock(m_mutex);

                if (!inExec)
                {
                    return;
                }

                if (m_events.find(inButton) == m_events.end())
                {
                    m_events[inButton] = {};
                }

                auto& events = m_events.at(inButton);

                if (events.find(inStatus) == events.end())
                {
                    events[inStatus] = {};
                }

                events.at(inStatus).push_back(std::move(inExec));
            }
            inline void exec(B inButton, Status inStatus)
            {
                const std::vector<std::function<void()>> callbacks = collect(inButton, inStatus);

                invoke(callbacks);
            }
            inline void repeat() { return; }
            inline void clear()
            {
                std::lock_guard<std::mutex> lock(m_mutex);

                m_pressed.clear();
                m_events.clear();
            }

        private:
            inline std::vector<std::function<void()>> callbacksFor(B inButton, Status inStatus) const
            {
                const auto button = m_events.find(inButton);
                if (button == m_events.end())
                {
                    return {};
                }

                const auto status = button->second.find(inStatus);
                if (status == button->second.end())
                {
                    return {};
                }

                return status->second;
            }
            inline std::vector<std::function<void()>> collect(B inButton, Status inStatus)
            {
                std::lock_guard<std::mutex> lock(m_mutex);

                if (!store(inButton, inStatus))
                {
                    return {};
                }

                return callbacksFor(inButton, inStatus);
            }
            inline void invoke(const std::vector<std::function<void()>>& inCallbacks) const
            {
                for (const std::function<void()>& function : inCallbacks)
                {
                    if (!function)
                    {
                        continue;
                    }

                    function();
                }
            }
            inline typename std::vector<PressablePressed<B>>::iterator findPressed(B inButton)
            {
                return std::find_if(
                    m_pressed.begin(),
                    m_pressed.end(),
                    [inButton](const PressablePressed<B>& inEntry) { return inEntry.button == inButton; }
                );
            }
            inline bool store(B inButton, Status inStatus)
            {
                auto foundButton = findPressed(inButton);

                if (inStatus == Status::Pressed)
                {
                    if (foundButton != m_pressed.end())
                    {
                        return false;
                    }

                    m_pressed.push_back({inButton});

                    return true;
                }

                if (foundButton == m_pressed.end())
                {
                    return false;
                }

                m_pressed.erase(foundButton);

                return true;
            }

        private:
            std::mutex                       m_mutex;
            std::vector<PressablePressed<B>> m_pressed;
            Events                           m_events;
        };
    }
}
