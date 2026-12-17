#include "Chicane/Box/Engine.hpp"

#include <cmath>
#include <exception>
#include <filesystem>
#include <system_error>
#include <thread>

#include "Chicane/Box.hpp"
#include "Chicane/Box/Animation.hpp"
#include "Chicane/Box/Asset/Preview.hpp"
#include "Chicane/Box/Asset/Type.hpp"
#include "Chicane/Box/Effect.hpp"
#include "Chicane/Box/Font.hpp"
#include "Chicane/Box/Material.hpp"
#include "Chicane/Box/Mesh.hpp"
#include "Chicane/Box/Model.hpp"
#include "Chicane/Box/Skeleton.hpp"
#include "Chicane/Box/Sky.hpp"
#include "Chicane/Box/Sound.hpp"
#include "Chicane/Box/Texture.hpp"

#include "Chicane/Core/Log.hpp"
#include "Chicane/Core/Tracer.hpp"
#include "Chicane/Core/Worker/Pool.hpp"

namespace Chicane
{
    namespace Box
    {
        static FileSystem::Path normalizePreviewPath(const FileSystem::Path& inFilePath)
        {
            return inFilePath.lexicallyNormal();
        }

        static std::filesystem::file_time_type previewWriteTime(const FileSystem::Path& inFilePath)
        {
            std::error_code                       error;
            const std::filesystem::file_time_type time =
                std::filesystem::last_write_time(inFilePath.toStandard(), error);
            if (error)
            {
                return {};
            }

            return time;
        }

        Engine::Engine()
            : m_assetObservable({}),
              m_previewObservable({}),
              m_cacheWriter(),
              m_cache(std::make_shared<AssetCache>()),
              m_previewCache(),
              m_previewOrder(),
              m_previewOrderIt(),
              m_assets(),
              m_previews(),
              m_previewUploads()
        {}

        void Engine::enqueuePreview(const String& inReference, const Image::Instance& inImage)
        {
            if (inReference.isEmpty() || !inImage)
            {
                return;
            }

            m_previewUploads.push({inReference, inImage});
        }

        void Engine::drainPreviews(std::vector<PreviewUpload>& outPending)
        {
            outPending = m_previewUploads.drain();
        }

        void Engine::erasePreview(const FileSystem::Path& inFilePath)
        {
            if (const auto order = m_previewOrderIt.find(inFilePath); order != m_previewOrderIt.end())
            {
                m_previewOrder.erase(order->second);
                m_previewOrderIt.erase(order);
            }

            m_previewCache.erase(inFilePath);
        }

        const AssetPreview* Engine::touchPreview(const FileSystem::Path& inFilePath)
        {
            const auto found = m_previewCache.find(inFilePath);
            if (found == m_previewCache.end() || !found->second.preview)
            {
                return nullptr;
            }

            if (!FileSystem::exists(inFilePath) || found->second.writeTime != previewWriteTime(inFilePath))
            {
                erasePreview(inFilePath);

                return nullptr;
            }

            const auto order = m_previewOrderIt.find(inFilePath);
            if (order != m_previewOrderIt.end())
            {
                m_previewOrder.splice(m_previewOrder.end(), m_previewOrder, order->second);
                order->second = std::prev(m_previewOrder.end());
            }

            return found->second.preview.get();
        }

        const AssetPreview* Engine::insertPreview(std::unique_ptr<AssetPreview> inPreview)
        {
            if (!inPreview)
            {
                return nullptr;
            }

            const FileSystem::Path key = normalizePreviewPath(inPreview->path);
            inPreview->path            = key;

            if (m_previewCache.find(key) == m_previewCache.end())
            {
                while (m_previewCache.size() >= AssetPreview::CACHE_LIMIT && !m_previewOrder.empty())
                {
                    const FileSystem::Path oldest = m_previewOrder.front();
                    m_previewOrder.pop_front();
                    m_previewOrderIt.erase(oldest);
                    m_previewCache.erase(oldest);
                }
            }

            if (const auto order = m_previewOrderIt.find(key); order != m_previewOrderIt.end())
            {
                m_previewOrder.erase(order->second);
                m_previewOrderIt.erase(order);
            }

            PreviewCacheEntry entry;
            entry.writeTime     = previewWriteTime(key);
            entry.preview       = std::move(inPreview);
            m_previewCache[key] = std::move(entry);
            m_previewOrder.push_back(key);
            m_previewOrderIt[key] = std::prev(m_previewOrder.end());

            const AssetPreview* preview = m_previewCache.at(key).preview.get();
            m_previewObservable.next(preview);

            return preview;
        }

        bool Engine::hasAsset(const FileSystem::Path& inSource) const
        {
            const std::shared_ptr<const AssetCache> cache = std::atomic_load(&m_cache);

            return cache->find(inSource) != cache->end();
        }

        template <class T>
        const T* Engine::addAsset(const FileSystem::Path& inSource)
        {
            const Asset* created = nullptr;
            const T*     result  = nullptr;
            {
                std::lock_guard<std::recursive_mutex> lock(m_cacheWriter);
                std::shared_ptr<const AssetCache>     current = std::atomic_load(&m_cache);
                auto                                  found   = current->find(inSource);
                if (found == current->end())
                {
                    const std::shared_ptr<const T> asset = std::make_shared<const T>(inSource);
                    current                              = std::atomic_load(&m_cache);
                    found                                = current->find(inSource);
                    if (found == current->end())
                    {
                        const std::shared_ptr<AssetCache> next = std::make_shared<AssetCache>(*current);
                        next->emplace(inSource, asset);
                        std::atomic_store(&m_cache, std::shared_ptr<const AssetCache>(next));
                        created = asset.get();
                        result  = asset.get();
                    }
                }

                if (!result)
                {
                    result = dynamic_cast<const T*>(found->second.get());
                }
            }
            if (created)
            {
                m_assets.queueNotify(created);
            }

            return result;
        }

        const Sound* Engine::loadSound(const FileSystem::Path& inFilePath)
        {
            if (getTypeFromExtension(inFilePath) != AssetType::Sound)
            {
                throw std::runtime_error(inFilePath.toString() + " is not a audio");
            }

            if (!hasAsset(inFilePath))
            {
                return addAsset<Sound>(inFilePath);
            }

            return getAsset<Sound>(inFilePath);
        }

        const Font* Engine::loadFont(const FileSystem::Path& inFilePath)
        {
            if (getTypeFromExtension(inFilePath) != AssetType::Font)
            {
                throw std::runtime_error(inFilePath.toString() + " is not a font");
            }

            if (!hasAsset(inFilePath))
            {
                return addAsset<Font>(inFilePath);
            }

            return getAsset<Font>(inFilePath);
        }

        const Model* Engine::loadModel(const FileSystem::Path& inFilePath)
        {
            if (getTypeFromExtension(inFilePath) != AssetType::Model)
            {
                throw std::runtime_error(inFilePath.toString() + " is not a model");
            }

            const bool bIsDefault = inFilePath == Model::DEFAULT_SOURCE;

            if (!bIsDefault && !FileSystem::exists(inFilePath))
            {
                return loadModel(Model::DEFAULT_SOURCE);
            }

            const Model* asset = hasAsset(inFilePath) ? getAsset<Model>(inFilePath) : addAsset<Model>(inFilePath);

            if (asset && !asset->getData().empty())
            {
                return asset;
            }

            if (!bIsDefault)
            {
                return loadModel(Model::DEFAULT_SOURCE);
            }

            return asset;
        }

        const Texture* Engine::loadTexture(const FileSystem::Path& inFilePath)
        {
            if (getTypeFromExtension(inFilePath) != AssetType::Texture)
            {
                throw std::runtime_error(inFilePath.toString() + "is not a texture");
            }

            const bool bIsDefault = inFilePath == Texture::DEFAULT_SOURCE;

            if (!bIsDefault && !FileSystem::exists(inFilePath))
            {
                return loadTexture(Texture::DEFAULT_SOURCE);
            }

            const Texture* asset = hasAsset(inFilePath) ? getAsset<Texture>(inFilePath) : addAsset<Texture>(inFilePath);

            if (asset && !asset->isEmpty())
            {
                return asset;
            }

            if (!bIsDefault)
            {
                return loadTexture(Texture::DEFAULT_SOURCE);
            }

            return asset;
        }

        const Skeleton* Engine::loadSkeleton(const FileSystem::Path& inFilePath)
        {
            if (getTypeFromExtension(inFilePath) != AssetType::Skeleton)
            {
                throw std::runtime_error(inFilePath.toString() + " is not a skeleton");
            }

            if (!hasAsset(inFilePath))
            {
                return addAsset<Skeleton>(inFilePath);
            }

            return getAsset<Skeleton>(inFilePath);
        }

        const Animation* Engine::loadAnimation(const FileSystem::Path& inFilePath)
        {
            if (getTypeFromExtension(inFilePath) != AssetType::Animation)
            {
                throw std::runtime_error(inFilePath.toString() + " is not an animation");
            }

            if (!hasAsset(inFilePath))
            {
                const Animation* asset = addAsset<Animation>(inFilePath);

                if (asset->hasSkeleton())
                {
                    const Skeleton* skeleton = loadSkeleton(asset->getSkeleton().getSource());
                    for (const AnimationTrack& track : asset->getClip().tracks)
                    {
                        if (track.name.isEmpty() || skeleton->hasBone(track.name))
                        {
                            continue;
                        }

                        throw std::runtime_error("Animation [" + asset->getId().toStandard() + "] track [" +
                                                 track.name.toStandard() + "] does not exist on skeleton [" +
                                                 skeleton->getId().toStandard() + "]");
                    }
                }

                return asset;
            }

            return getAsset<Animation>(inFilePath);
        }

        const Material* Engine::loadMaterial(const FileSystem::Path& inFilePath)
        {
            if (getTypeFromExtension(inFilePath) != AssetType::Material)
            {
                throw std::runtime_error(inFilePath.toString() + " is not a material");
            }

            if (!hasAsset(inFilePath))
            {
                const Material* asset = addAsset<Material>(inFilePath);
                for (const auto& [map, texture] : asset->getTextures())
                {
                    loadTexture(texture.getSource());
                }

                return asset;
            }

            return getAsset<Material>(inFilePath);
        }

        const Mesh* Engine::loadMesh(const FileSystem::Path& inFilePath)
        {
            if (getTypeFromExtension(inFilePath) != AssetType::Mesh)
            {
                throw std::runtime_error(inFilePath.toString() + "is not a mesh");
            }

            if (!hasAsset(inFilePath))
            {
                const Mesh* asset = addAsset<Mesh>(inFilePath);

                if (asset->hasSkeleton())
                {
                    loadSkeleton(asset->getSkeleton().getSource());
                }

                const std::vector<AssetReference>& animations = asset->getAnimations();
                WorkerPool::sParallel(animations.size(),
                                      [this, &animations](std::size_t index)
                                      { loadAnimation(animations[index].getSource()); });

                const std::vector<MeshGroup>& groups = asset->getGroups();
                WorkerPool::sParallel(groups.size(),
                                      [this, &groups](std::size_t index)
                                      {
                                          const MeshGroup& group = groups[index];
                                          if (group.hasMaterial())
                                          {
                                              loadMaterial(group.getMaterial().getSource());
                                          }
                                          loadModel(group.getModel().getSource());
                                      });

                return asset;
            }

            return getAsset<Mesh>(inFilePath);
        }

        const Effect* Engine::loadEffect(const FileSystem::Path& inFilePath)
        {
            if (getTypeFromExtension(inFilePath) != AssetType::Effect)
            {
                throw std::runtime_error(inFilePath.toString() + " is not an effect");
            }

            if (!hasAsset(inFilePath))
            {
                return addAsset<Effect>(inFilePath);
            }

            return getAsset<Effect>(inFilePath);
        }

        const Sky* Engine::loadSky(const FileSystem::Path& inFilePath)
        {
            if (getTypeFromExtension(inFilePath) != AssetType::Sky)
            {
                throw std::runtime_error(inFilePath.toString() + " is not a skybox");
            }

            if (!hasAsset(inFilePath))
            {
                const Sky* asset = addAsset<Sky>(inFilePath);

                for (const AssetReference& texture : asset->getTextures())
                {
                    loadTexture(texture.getSource());
                }

                loadModel(asset->getModel().getSource());

                return asset;
            }

            return getAsset<Sky>(inFilePath);
        }

        std::vector<const Asset*> Engine::getById(const String& inId) const
        {
            const std::shared_ptr<const AssetCache> cache = std::atomic_load(&m_cache);
            std::vector<const Asset*>               result;

            for (const auto& [path, asset] : *cache)
            {
                if (!asset->getId().equals(inId))
                {
                    continue;
                }

                result.push_back(asset.get());
            }

            return result;
        }

        std::vector<const Asset*> Engine::getLoaded() const
        {
            const std::shared_ptr<const AssetCache> cache = std::atomic_load(&m_cache);
            std::vector<const Asset*>               result;
            result.reserve(cache->size());

            for (const auto& [path, asset] : *cache)
            {
                if (asset)
                {
                    result.push_back(asset.get());
                }
            }

            return result;
        }

        const Asset* Engine::findLoaded(const FileSystem::Path& inFilePath) const
        {
            return getAsset(inFilePath);
        }

        const Font* Engine::findFont(const String& inFamily, float inWeight) const
        {
            const std::shared_ptr<const AssetCache> cache     = std::atomic_load(&m_cache);
            const Font*                             result    = nullptr;
            float                                   bestDelta = 0.0f;

            for (const auto& [path, asset] : *cache)
            {
                const Font* font = dynamic_cast<const Font*>(asset.get());

                if (!font)
                {
                    continue;
                }

                const FontFamily& data = font->getData();

                if (!font->getId().equals(inFamily) && !data.getName().equals(inFamily) &&
                    !data.getFamily().equals(inFamily))
                {
                    continue;
                }

                const bool bDoesCover =
                    data.isVariable() && inWeight >= data.getWeightMin() && inWeight <= data.getWeightMax();
                const float delta = bDoesCover ? 0.0f : std::fabs(data.getWeight() - inWeight);

                if (!result || delta < bestDelta ||
                    (delta == bestDelta && result->getData().isVariable() && !data.isVariable()))
                {
                    result    = font;
                    bestDelta = delta;
                }
            }

            if (result)
            {
                return result;
            }

            return getById<Font>(inFamily);
        }

        void Engine::notify(const Asset* inAsset)
        {
            if (!inAsset)
            {
                return;
            }

            m_assetObservable.next(inAsset);
        }

        const Asset* Engine::decodeAsset(const FileSystem::Path& inFilePath)
        {
            switch (getTypeFromExtension(inFilePath))
            {
            case AssetType::Animation:
                return loadAnimation(inFilePath);

            case AssetType::Font:
                return loadFont(inFilePath);

            case AssetType::Mesh:
                return loadMesh(inFilePath);

            case AssetType::Model:
                return loadModel(inFilePath);

            case AssetType::Skeleton:
                return loadSkeleton(inFilePath);

            case AssetType::Sound:
                return loadSound(inFilePath);

            case AssetType::Sky:
                return loadSky(inFilePath);

            case AssetType::Texture:
                return loadTexture(inFilePath);

            case AssetType::Material:
                return loadMaterial(inFilePath);

            case AssetType::Effect:
                return loadEffect(inFilePath);

            default:
                return nullptr;
            }
        }

        const Asset* Engine::load(const FileSystem::Path& inFilePath)
        {
            if (const Asset* cached = getAsset(inFilePath))
            {
                return cached;
            }

            if (!isFileAsset(inFilePath))
            {
                Log::warning("File [%s] is not a valid asset", inFilePath.toChar());

                return nullptr;
            }

            if (WorkerPoolParallel::sIsWorker())
            {
                return decodeAsset(inFilePath);
            }

            request(inFilePath);

            while (!getAsset(inFilePath) && m_assets.isPending(inFilePath))
            {
                pump();
                std::this_thread::yield();
            }

            pump();

            return getAsset(inFilePath);
        }

        void Engine::request(const FileSystem::Path& inFilePath)
        {
            if (inFilePath.isEmpty())
            {
                return;
            }

            if (getAsset(inFilePath))
            {
                return;
            }

            if (!isFileAsset(inFilePath))
            {
                return;
            }

            m_assets.enqueue(*this, inFilePath);
        }

        void Engine::pump()
        {
            CH_TRACER_SCOPE_NAMED("Assets");

            std::vector<const Asset*> ready;
            m_assets.drain(ready);

            for (const Asset* asset : ready)
            {
                notify(asset);
            }
        }

        const AssetPreview* Engine::findPreview(const FileSystem::Path& inFilePath)
        {
            if (inFilePath.isEmpty())
            {
                return nullptr;
            }

            return touchPreview(normalizePreviewPath(inFilePath));
        }

        bool Engine::embedPreview(const FileSystem::Path& inFilePath)
        {
            if (inFilePath.isEmpty() || !FileSystem::exists(inFilePath) || !isFileAsset(inFilePath))
            {
                return false;
            }

            try
            {
                std::unique_ptr<AssetPreview> preview = decodePreview(inFilePath, false);
                if (!preview || !preview->image)
                {
                    return false;
                }

                return AssetPreview::sBake(inFilePath, preview->type, *preview->image);
            }
            catch (const std::exception& exception)
            {
                Log::warning("Failed to embed preview for [%s]: %s", inFilePath.toChar(), exception.what());

                return false;
            }
            catch (...)
            {
                Log::warning("Failed to embed preview for [%s]", inFilePath.toChar());

                return false;
            }
        }

        const AssetPreview* Engine::loadPreview(const FileSystem::Path& inFilePath)
        {
            if (inFilePath.isEmpty())
            {
                return nullptr;
            }

            const FileSystem::Path path = normalizePreviewPath(inFilePath);
            if (const AssetPreview* cached = touchPreview(path))
            {
                return cached;
            }

            std::unique_ptr<AssetPreview> preview;
            try
            {
                preview = decodePreview(path);
            }
            catch (...)
            {
                return nullptr;
            }

            return insertPreview(std::move(preview));
        }

        void Engine::requestPreview(const FileSystem::Path& inFilePath)
        {
            if (inFilePath.isEmpty())
            {
                return;
            }

            const FileSystem::Path path = normalizePreviewPath(inFilePath);
            if (touchPreview(path))
            {
                return;
            }

            m_previews.enqueue(path);
        }

        void Engine::pumpPreview()
        {
            CH_TRACER_SCOPE_NAMED("Asset Previews");

            std::vector<std::unique_ptr<AssetPreview>> ready;
            m_previews.drain(ready);

            for (std::unique_ptr<AssetPreview>& preview : ready)
            {
                insertPreview(std::move(preview));
            }
        }

        AssetSubscription Engine::watch(AssetSubscription::NextCallback     inNext,
                                        AssetSubscription::ErrorCallback    inError,
                                        AssetSubscription::CompleteCallback inComplete)
        {
            return m_assetObservable.subscribe(inNext, inError, inComplete);
        }

        PreviewSubscription Engine::watchPreview(PreviewSubscription::NextCallback     inNext,
                                                 PreviewSubscription::ErrorCallback    inError,
                                                 PreviewSubscription::CompleteCallback inComplete)
        {
            return m_previewObservable.subscribe(inNext, inError, inComplete);
        }
    }
}
