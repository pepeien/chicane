#pragma once

#include <list>
#include <unordered_map>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset/Preview/CacheEntry.hpp"

#include "Chicane/Core/FileSystem.hpp"

namespace Chicane
{
    namespace Box
    {
        struct CHICANE_BOX EnginePreviewStore
        {
        public:
            EnginePreviewStore()                                     = default;
            EnginePreviewStore(const EnginePreviewStore&)            = delete;
            EnginePreviewStore& operator=(const EnginePreviewStore&) = delete;

        public:
            std::unordered_map<FileSystem::Path, PreviewCacheEntry>                     entries;
            std::list<FileSystem::Path>                                                 order;
            std::unordered_map<FileSystem::Path, std::list<FileSystem::Path>::iterator> orderIt;
        };
    }
}
