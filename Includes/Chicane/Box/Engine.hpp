#pragma once

#include <atomic>
#include <list>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset.hpp"
#include "Chicane/Box/Asset/Preview.hpp"
#include "Chicane/Box/Asset/Preview/CacheEntry.hpp"
#include "Chicane/Box/Asset/Preview/Service.hpp"
#include "Chicane/Box/Asset/Preview/Upload.hpp"
#include "Chicane/Box/Asset/Service.hpp"
#include "Chicane/Core/Mailbox.hpp"

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX Engine
        {
        public:
            using AssetCache = std::unordered_map<FileSystem::Path, std::shared_ptr<const Asset>>;

        public:
            Engine();
            ~Engine()             = default;
            Engine(const Engine&) = delete;
            Engine(Engine&&)      = delete;

        public:
            Engine& operator=(const Engine&) = delete;
            Engine& operator=(Engine&&)      = delete;

        public:
            bool embedPreview(const FileSystem::Path& inFilePath);
            std::vector<const Asset*> getById(const String& inId) const;
            std::vector<const Asset*> getLoaded() const;
            template <typename T>
            inline const T* getById(const String& inId) const
            {
                for (const Asset* asset : getById(inId))
                {
                    if (const T* result = dynamic_cast<const T*>(asset))
                    {
                        return result;
                    }
                }

                return nullptr;
            }
            const Asset* findLoaded(const FileSystem::Path& inFilePath) const;
            const class Font* findFont(const String& inFamily, float inWeight) const;
            void notify(const Asset* inAsset);
            const Asset* decodeAsset(const FileSystem::Path& inFilePath);
            const Asset* load(const FileSystem::Path& inFilePath);
            template <typename T>
            inline const T* load(const FileSystem::Path& inFilePath)
            {
                return static_cast<const T*>(load(inFilePath));
            }
            void request(const FileSystem::Path& inFilePath);
            void pump();
            const AssetPreview* findPreview(const FileSystem::Path& inFilePath);
            const AssetPreview* loadPreview(const FileSystem::Path& inFilePath);
            void requestPreview(const FileSystem::Path& inFilePath);
            void pumpPreview();
            void enqueuePreview(const String& inReference, const Image::Instance& inImage);
            void drainPreviews(std::vector<PreviewUpload>& outPending);
            AssetSubscription watch(
                AssetSubscription::NextCallback     inNext,
                AssetSubscription::ErrorCallback    inError    = nullptr,
                AssetSubscription::CompleteCallback inComplete = nullptr
            );
            PreviewSubscription watchPreview(
                PreviewSubscription::NextCallback     inNext,
                PreviewSubscription::ErrorCallback    inError    = nullptr,
                PreviewSubscription::CompleteCallback inComplete = nullptr
            );

        private:
            bool hasAsset(const FileSystem::Path& inSource) const;
            template <class T = Asset>
            const T* getAsset(const FileSystem::Path& inSource) const
            {
                const std::shared_ptr<const AssetCache> cache = std::atomic_load(&m_cache);
                const auto                              found = cache->find(inSource);
                if (found == cache->end())
                {
                    return nullptr;
                }

                return dynamic_cast<const T*>(found->second.get());
            }
            template <class T = Asset>
            const T* addAsset(const FileSystem::Path& inSource);
            const class Sound* loadSound(const FileSystem::Path& inFilePath);
            const class Font* loadFont(const FileSystem::Path& inFilePath);
            const class Model* loadModel(const FileSystem::Path& inFilePath);
            const class Texture* loadTexture(const FileSystem::Path& inFilePath);
            const class Skeleton* loadSkeleton(const FileSystem::Path& inFilePath);
            const class Animation* loadAnimation(const FileSystem::Path& inFilePath);
            const class Material* loadMaterial(const FileSystem::Path& inFilePath);
            const class Mesh* loadMesh(const FileSystem::Path& inFilePath);
            const class Effect* loadEffect(const FileSystem::Path& inFilePath);
            const class Sky* loadSky(const FileSystem::Path& inFilePath);
            void erasePreview(const FileSystem::Path& inFilePath);
            const AssetPreview* touchPreview(const FileSystem::Path& inFilePath);
            const AssetPreview* insertPreview(std::unique_ptr<AssetPreview> inPreview);

        private:
            AssetObservable                                                             m_assetObservable;
            PreviewObservable                                                           m_previewObservable;
            std::recursive_mutex                                                        m_cacheWriter;
            std::shared_ptr<const AssetCache>                                           m_cache;
            std::unordered_map<FileSystem::Path, PreviewCacheEntry>                     m_previewCache;
            std::list<FileSystem::Path>                                                 m_previewOrder;
            std::unordered_map<FileSystem::Path, std::list<FileSystem::Path>::iterator> m_previewOrderIt;
            AssetService                                                                m_assets;
            PreviewService                                                              m_previews;
            Mailbox<PreviewUpload>                                                      m_previewUploads;
        };
    }
}
