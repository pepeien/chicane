#pragma once

#include <memory>
#include <mutex>
#include <unordered_map>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset.hpp"

#include "Chicane/Core/FileSystem.hpp"

namespace Chicane
{
    namespace Box
    {
        using AssetCache = std::unordered_map<FileSystem::Path, std::shared_ptr<const Asset>>;

        struct CHICANE_BOX EngineCache
        {
        public:
            std::recursive_mutex              writer;
            std::shared_ptr<const AssetCache> assets = std::make_shared<AssetCache>();
        };
    }
}
