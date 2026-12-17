#include "Chicane/Box.hpp"

#include <cmath>
#include <filesystem>
#include <list>
#include <memory>
#include <mutex>
#include <system_error>
#include <thread>
#include <unordered_map>
#include <vector>

#include "Chicane/Box/Animation.hpp"
#include "Chicane/Core/Tracer.hpp"
#include "Chicane/Box/Asset/Type.hpp"
#include "Chicane/Box/Asset/Preview.hpp"
#include "Chicane/Box/Asset/Preview/CacheEntry.hpp"
#include "Chicane/Box/Asset/Preview/Service.hpp"
#include "Chicane/Box/Asset/Service.hpp"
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
#include "Chicane/Core/Math/Mat/Mat4.hpp"
#include "Chicane/Core/Math/Vertex.hpp"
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

        static void appendGeometry(const ModelParsed::Map& inModels,
                                   Vertex::List&           outVertices,
                                   Vertex::Indices&        outIndices,
                                   const Mat4&             inTransform = Mat4(1.0f))
        {
            for (const auto& entry : inModels)
            {
                const ModelParsed& data = entry.second;
                if (data.vertices.empty())
                {
                    continue;
                }

                const Vertex::Index base = static_cast<Vertex::Index>(outVertices.size());
                outVertices.reserve(outVertices.size() + data.vertices.size());
                for (const Vertex& vertex : data.vertices)
                {
                    Vertex copy   = vertex;
                    copy.position = inTransform * vertex.position;
                    outVertices.push_back(copy);
                }

                if (data.indices.empty())
                {
                    for (Vertex::Index i = 0; i < static_cast<Vertex::Index>(data.vertices.size()); i++)
                    {
                        outIndices.push_back(base + i);
                    }

                    continue;
                }

                for (const Vertex::Index index : data.indices)
                {
                    outIndices.push_back(base + index);
                }
            }
        }

        static Image::Instance loadTextureImage(const FileSystem::Path& inFilePath)
        {
            if (!FileSystem::exists(inFilePath))
            {
                return nullptr;
            }

            try
            {
                const Texture texture(inFilePath);
                if (Image::Instance image = texture.getData().lock())
                {
                    if (image->getPixels() != nullptr || image->getFloatPixels() != nullptr)
                    {
                        return image;
                    }
                }

                const std::shared_ptr<ImageMipChain> chain = texture.getMipChain(0);
                if (chain)
                {
                    if (Image::Instance image = chain->decode(0))
                    {
                        return image;
                    }
                }
            }
            catch (...)
            {}

            return nullptr;
        }

        static Image::Instance loadMaterialBaseImage(const AssetReference& inMaterial)
        {
            if (!inMaterial.isValid())
            {
                return nullptr;
            }

            try
            {
                const Material material(inMaterial.getSource());
                if (!material.hasTexture(TextureMaterial::Albedo))
                {
                    return nullptr;
                }

                return loadTextureImage(material.getTexture(TextureMaterial::Albedo).getSource());
            }
            catch (...)
            {
                return nullptr;
            }
        }

        static void orientTexturePreview(AssetPreview& inPreview)
        {
            const Image::Instance source = inPreview.image;
            if (!source || source->getPixels() == nullptr || source->getWidth() <= 0 || source->getHeight() <= 0)
            {
                return;
            }

            const int                  width  = source->getWidth();
            const int                  height = source->getHeight();
            std::vector<unsigned char> pixels(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) *
                                              static_cast<std::size_t>(AssetPreview::CHANNELS));
            source->blit(pixels.data(), width, height);

            inPreview.image =
                std::make_shared<Image>(pixels.data(), width, height, AssetPreview::CHANNELS, AssetPreview::CHANNELS);
        }

        static std::unique_ptr<AssetPreview> decodeTexturePreview(const FileSystem::Path& inFilePath,
                                                                  bool                    bInShouldUseStored)
        {
            if (!FileSystem::exists(inFilePath))
            {
                return nullptr;
            }

            if (bInShouldUseStored)
            {
                if (std::unique_ptr<AssetPreview> preview = AssetPreview::sRead(inFilePath))
                {
                    preview->path = inFilePath;
                    preview->type = AssetType::Texture;
                    orientTexturePreview(*preview);

                    return preview;
                }
            }

            const Texture    texture(inFilePath);
            Image::Reference data = texture.getData();
            if (data.expired())
            {
                return nullptr;
            }

            const Image::Instance image = data.lock();
            if (!image)
            {
                return nullptr;
            }

            std::unique_ptr<AssetPreview> preview = AssetPreview::sCreate(inFilePath, AssetType::Texture, *image);
            if (preview)
            {
                orientTexturePreview(*preview);
            }

            return preview;
        }

        static std::unique_ptr<AssetPreview> decodeMaterialPreview(const FileSystem::Path& inFilePath,
                                                                   bool                    bInShouldUseStored)
        {
            if (!FileSystem::exists(inFilePath))
            {
                return nullptr;
            }

            if (bInShouldUseStored)
            {
                if (std::unique_ptr<AssetPreview> preview = AssetPreview::sRead(inFilePath))
                {
                    preview->path = inFilePath;
                    preview->type = AssetType::Material;

                    return preview;
                }
            }

            const Material  material(inFilePath);
            Image::Instance image = nullptr;
            if (material.hasTexture(TextureMaterial::Albedo))
            {
                image = loadTextureImage(material.getTexture(TextureMaterial::Albedo).getSource());
            }

            FileSystem::Path modelPath = "Assets/Engine/Models/ShaderBall.bmdl";
            if (!FileSystem::exists(modelPath))
            {
                modelPath = Model::SPHERE_SOURCE;
            }

            if (FileSystem::exists(modelPath))
            {
                const Model             model(modelPath);
                const ModelParsed::Map& models = model.getData();
                if (!models.empty())
                {
                    Vertex::List    vertices = {};
                    Vertex::Indices indices  = {};
                    appendGeometry(models, vertices, indices);

                    std::vector<Image::Instance> faces = {};
                    if (FileSystem::exists(Sky::PREVIEW_SOURCE))
                    {
                        const Sky sky(Sky::PREVIEW_SOURCE);
                        for (const AssetReference& texture : sky.getTextures())
                        {
                            if (Image::Instance face = loadTextureImage(texture.getSource()))
                            {
                                faces.push_back(face);
                            }
                        }
                    }

                    std::unique_ptr<AssetPreview> preview =
                        AssetPreview::sCreateFromGeometry(inFilePath, vertices, indices, image, faces);
                    if (preview)
                    {
                        preview->type = AssetType::Material;
                    }

                    return preview;
                }
            }

            if (!image)
            {
                return nullptr;
            }

            std::unique_ptr<AssetPreview> preview = AssetPreview::sCreate(inFilePath, AssetType::Material, *image);
            if (preview)
            {
                orientTexturePreview(*preview);
            }

            return preview;
        }

        std::unique_ptr<AssetPreview> decodePreview(const FileSystem::Path& inFilePath, bool bInShouldUseStored)
        {
            switch (getTypeFromExtension(inFilePath))
            {
            case AssetType::Texture:
                return decodeTexturePreview(inFilePath, bInShouldUseStored);

            case AssetType::Material:
                return decodeMaterialPreview(inFilePath, bInShouldUseStored);

            case AssetType::Mesh: {
                if (!FileSystem::exists(inFilePath))
                {
                    return nullptr;
                }

                if (bInShouldUseStored)
                {
                    if (std::unique_ptr<AssetPreview> preview = AssetPreview::sRead(inFilePath))
                    {
                        preview->path = inFilePath;
                        preview->type = AssetType::Mesh;

                        return preview;
                    }
                }

                const Mesh mesh(inFilePath);
                if (mesh.getGroups().empty())
                {
                    return nullptr;
                }

                std::vector<PreviewGeometryBatch> batches = {};

                for (const MeshGroup& group : mesh.getGroups())
                {
                    const FileSystem::Path modelPath = group.getModel().getSource();
                    if (!FileSystem::exists(modelPath))
                    {
                        continue;
                    }

                    const Model             model(modelPath);
                    const ModelParsed::Map& models = model.getData();
                    if (models.empty())
                    {
                        continue;
                    }

                    auto found = models.find(group.getModel().getReference());
                    if (found == models.end())
                    {
                        found = models.begin();
                    }

                    ModelParsed::Map selected = {};
                    selected[found->first]    = found->second;

                    PreviewGeometryBatch batch;
                    appendGeometry(selected, batch.vertices, batch.indices, group.getModelMatrix());
                    if (batch.vertices.empty())
                    {
                        continue;
                    }

                    if (group.hasMaterial())
                    {
                        batch.texture = loadMaterialBaseImage(group.getMaterial());
                    }

                    batches.push_back(std::move(batch));
                }

                return AssetPreview::sCreateFromGeometry(inFilePath, batches);
            }

            case AssetType::Model: {
                if (!FileSystem::exists(inFilePath))
                {
                    return nullptr;
                }

                if (bInShouldUseStored)
                {
                    if (std::unique_ptr<AssetPreview> preview = AssetPreview::sRead(inFilePath))
                    {
                        preview->path = inFilePath;
                        preview->type = AssetType::Model;

                        return preview;
                    }
                }

                const Model     model(inFilePath);
                Vertex::List    vertices = {};
                Vertex::Indices indices  = {};
                appendGeometry(model.getData(), vertices, indices);

                std::unique_ptr<AssetPreview> preview =
                    AssetPreview::sCreateFromGeometry(inFilePath, vertices, indices);
                if (preview)
                {
                    preview->type = AssetType::Model;
                }

                return preview;
            }

            case AssetType::Sound: {
                if (!FileSystem::exists(inFilePath))
                {
                    return nullptr;
                }

                if (bInShouldUseStored)
                {
                    if (std::unique_ptr<AssetPreview> preview = AssetPreview::sRead(inFilePath))
                    {
                        preview->path = inFilePath;
                        preview->type = AssetType::Sound;

                        return preview;
                    }
                }

                const Sound sound(inFilePath);

                return AssetPreview::sCreateFromSound(inFilePath, sound.getData());
            }

            case AssetType::Font: {
                if (!FileSystem::exists(inFilePath))
                {
                    return nullptr;
                }

                if (bInShouldUseStored)
                {
                    if (std::unique_ptr<AssetPreview> preview = AssetPreview::sRead(inFilePath))
                    {
                        preview->path = inFilePath;
                        preview->type = AssetType::Font;

                        return preview;
                    }
                }

                const Font        font(inFilePath);
                const FontFamily& family = font.getData();
                String            label  = family.getFamily();
                if (label.isEmpty())
                {
                    label = family.getName();
                }

                if (label.isEmpty())
                {
                    label = font.getId();
                }

                return AssetPreview::sCreateFromFont(inFilePath, family, label);
            }

            case AssetType::Sky: {
                if (!FileSystem::exists(inFilePath))
                {
                    return nullptr;
                }

                if (bInShouldUseStored)
                {
                    if (std::unique_ptr<AssetPreview> preview = AssetPreview::sRead(inFilePath))
                    {
                        preview->path = inFilePath;
                        preview->type = AssetType::Sky;

                        return preview;
                    }
                }

                const Sky sky(inFilePath);

                Vertex::List     vertices  = {};
                Vertex::Indices  indices   = {};
                FileSystem::Path modelPath = sky.getModel().getSource();
                if (modelPath.isEmpty() || !FileSystem::exists(modelPath))
                {
                    modelPath = sky.getKind() == SkyKind::Panorama ? Sky::DOME_SOURCE : Sky::BOX_SOURCE;
                }

                if (FileSystem::exists(modelPath))
                {
                    const Model             model(modelPath);
                    const ModelParsed::Map& models = model.getData();
                    if (!models.empty())
                    {
                        auto found = models.find(sky.getModel().getReference());
                        if (found == models.end())
                        {
                            found = models.begin();
                        }

                        ModelParsed::Map selected = {};
                        selected[found->first]    = found->second;
                        appendGeometry(selected, vertices, indices);
                    }
                }

                std::vector<Image::Instance> faces = {};
                for (const AssetReference& texture : sky.getTextures())
                {
                    if (Image::Instance image = loadTextureImage(texture.getSource()))
                    {
                        faces.push_back(image);
                    }
                }

                std::unique_ptr<AssetPreview> preview =
                    AssetPreview::sCreateFromSky(inFilePath, vertices, indices, faces);
                if (preview)
                {
                    preview->type = AssetType::Sky;
                }

                return preview;
            }

            default:
                return nullptr;
            }
        }

    }
}
