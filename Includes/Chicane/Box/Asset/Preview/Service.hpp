#pragma once

#include <memory>
#include <unordered_set>
#include <vector>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset/Preview/Service/Ready.hpp"

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Mailbox.hpp"

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX PreviewService
        {
        public:
            PreviewService() = default;

        public:
            // Queue
            void enqueue(const FileSystem::Path& inFilePath);
            void drain(std::vector<std::unique_ptr<AssetPreview>>& outReady);

        private:
            // Queue
            void finish(const FileSystem::Path& inFilePath, std::unique_ptr<AssetPreview> inPreview);

        private:
            // Flight
            std::unordered_set<FileSystem::Path> m_inFlight;

            // Ready
            Mailbox<PreviewServiceReady>         m_ready;
        };
    }
}
