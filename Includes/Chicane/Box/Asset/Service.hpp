#pragma once

#include <mutex>
#include <unordered_set>
#include <vector>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset.hpp"

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Mailbox.hpp"

namespace Chicane
{
    namespace Box
    {
        class Engine;

        class CHICANE_BOX AssetService
        {
            friend class Engine;

        public:
            AssetService() = default;

        public:
            // Status
            bool isPending(const FileSystem::Path& inFilePath) const;

            // Queue
            void enqueue(Engine& inEngine, const FileSystem::Path& inFilePath);
            void queueNotify(const Asset* inAsset);
            void drain(std::vector<const Asset*>& outReady);

        private:
            // Queue
            void finish(const FileSystem::Path& inFilePath);

        private:
            // Lock
            mutable std::mutex                   m_mutex;

            // Flight
            std::unordered_set<FileSystem::Path> m_inFlight;

            // Ready
            Mailbox<FileSystem::Path>            m_ready;
            Mailbox<const Asset*>                m_notify;
        };
    }
}
