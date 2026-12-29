#pragma once

#include <atomic>
#include <memory>
#include <vector>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset.hpp"
#include "Chicane/Box/Asset/Preview.hpp"
#include "Chicane/Box/Asset/Preview/Service.hpp"
#include "Chicane/Box/Asset/Preview/Upload.hpp"
#include "Chicane/Box/Asset/Service.hpp"
#include "Chicane/Box/Engine/Cache.hpp"
#include "Chicane/Box/Engine/Events.hpp"
#include "Chicane/Box/Engine/PreviewStore.hpp"
#include "Chicane/Core/Mailbox.hpp"

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX Engine
        {
        public:
            Engine();
            ~Engine()             = default;
            Engine(const Engine&) = delete;
            Engine(Engine&&)      = delete;

        public:
            Engine& operator=(const Engine&) = delete;
            Engine& operator=(Engine&&)      = delete;

        public:
            // Status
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
            const AssetPreview* findPreview(const FileSystem::Path& inFilePath);

            // Lifecycle
            void pump();
            void pumpPreview();

            // Asset
            const Asset* decodeAsset(const FileSystem::Path& inFilePath);
            const Asset* load(const FileSystem::Path& inFilePath);

            template <typename T>
            inline const T* load(const FileSystem::Path& inFilePath)
            {
                return static_cast<const T*>(load(inFilePath));
            }

            void request(const FileSystem::Path& inFilePath);
            void notify(const Asset* inAsset);

            // Preview
            bool embedPreview(const FileSystem::Path& inFilePath);
            const AssetPreview* loadPreview(const FileSystem::Path& inFilePath);
            void requestPreview(const FileSystem::Path& inFilePath);
            void enqueuePreview(const String& inReference, const Image::Instance& inImage);
            void drainPreviews(std::vector<PreviewUpload>& outPending);

            // Event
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
            // Cache
            bool hasAsset(const FileSystem::Path& inSource) const;
            template <class T = Asset>
            const T* getAsset(const FileSystem::Path& inSource) const
            {
                const std::shared_ptr<const AssetCache> cache = std::atomic_load(&m_cache.assets);
                const auto                              found = cache->find(inSource);
                if (found == cache->end())
                {
                    return nullptr;
                }

                return dynamic_cast<const T*>(found->second.get());
            }

            template <class T = Asset>
            const T* addAsset(const FileSystem::Path& inSource);

            // Load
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

            // Preview
            void erasePreview(const FileSystem::Path& inFilePath);
            const AssetPreview* touchPreview(const FileSystem::Path& inFilePath);
            const AssetPreview* insertPreview(std::unique_ptr<AssetPreview> inPreview);

        private:
            // Event
            EngineEvents           m_events;

            // Cache
            EngineCache            m_cache;

            // Preview
            EnginePreviewStore     m_previewStore;
            PreviewService         m_previews;
            Mailbox<PreviewUpload> m_previewUploads;

            // Asset
            AssetService           m_assets;
        };
    }
}
