#include "Chicane/Core/Script/Channel.hpp"

namespace Chicane
{
    namespace Script
    {
        Queue& Channel::sToView()
        {
            static Queue queue;

            return queue;
        }

        Queue& Channel::sToScene()
        {
            static Queue queue;

            return queue;
        }

        static std::mutex& scenePushMutex()
        {
            static std::mutex mutex;

            return mutex;
        }

        static std::unordered_map<void*, Channel::Push>& scenePushes()
        {
            static std::unordered_map<void*, Channel::Push> pushes;

            return pushes;
        }

        void Channel::setScenePush(void* inInstance, Push inPush)
        {
            std::lock_guard<std::mutex> lock(scenePushMutex());

            if (!inInstance || !inPush)
            {
                scenePushes().erase(inInstance);

                return;
            }

            scenePushes()[inInstance] = std::move(inPush);
        }

        void Channel::pushToScene(void* inInstance, const Event& inEvent)
        {
            Push push;
            {
                std::lock_guard<std::mutex> lock(scenePushMutex());
                const auto                  found = scenePushes().find(inInstance);

                if (found == scenePushes().end())
                {
                    return;
                }

                push = found->second;
            }

            if (push)
            {
                push(inEvent);
            }
        }
    }
}
