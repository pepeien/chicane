#include "Chicane/Box/Asset/Preview.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <limits>
#include <vector>

#include "Chicane/Box/Asset/Type.hpp"

#include "Chicane/Core/Base64.hpp"
#include "Chicane/Core/Image.hpp"
#include "Chicane/Core/Log.hpp"
#include "Chicane/Core/Math.hpp"
#include "Chicane/Core/Xml.hpp"

namespace Chicane
{
    namespace Box
    {
        static void writeRgba(unsigned char* outPixel, const Color::Rgba& inColor)
        {
            outPixel[0] = inColor.r;
            outPixel[1] = inColor.g;
            outPixel[2] = inColor.b;
            outPixel[3] = inColor.a;
        }

        static void writeRgba(std::vector<unsigned char>& outPixels, std::size_t inIndex, const Color::Rgba& inColor)
        {
            writeRgba(outPixels.data() + (inIndex * static_cast<std::size_t>(AssetPreview::CHANNELS)), inColor);
        }

        static void writeRgba(std::vector<unsigned char>& outPixels, std::size_t inIndex, const unsigned char* inColor)
        {
            std::memcpy(outPixels.data() + (inIndex * static_cast<std::size_t>(AssetPreview::CHANNELS)),
                        inColor,
                        static_cast<std::size_t>(AssetPreview::CHANNELS));
        }

        static Color::Rgba scaledRgb(const Color::Rgba& inColor, float inScale)
        {
            auto channel = [inScale](std::uint8_t inValue)
            {
                return static_cast<std::uint8_t>(
                    std::clamp(static_cast<float>(inValue) * inScale, 0.0f, AssetPreview::CHANNEL_MAX));
            };

            return Color::Rgba(channel(inColor.r), channel(inColor.g), channel(inColor.b), inColor.a);
        }

        static void fillBackground(std::vector<unsigned char>& outPixels)
        {
            const std::size_t pixelCount = outPixels.size() / static_cast<std::size_t>(AssetPreview::CHANNELS);
            for (std::size_t i = 0; i < pixelCount; i++)
            {
                writeRgba(outPixels, i, AssetPreview::BACKGROUND_COLOR);
            }
        }

        static std::unique_ptr<AssetPreview> parsePreviewNode(const XmlNode& inNode, const FileSystem::Path& inAsset)
        {
            if (inNode.empty() || !String(inNode.getName()).equals(AssetPreview::TAG))
            {
                return nullptr;
            }

            const int width  = Xml::parseInt(inNode.getAttribute(AssetPreview::WIDTH_ATTRIBUTE_NAME), 0);
            const int height = Xml::parseInt(inNode.getAttribute(AssetPreview::HEIGHT_ATTRIBUTE_NAME), 0);
            if (width <= 0 || height <= 0)
            {
                return nullptr;
            }

            const Image::Raw encoded = Base64::decodeToUnsigned(inNode.getText());
            if (encoded.empty())
            {
                return nullptr;
            }

            Image::Instance image;
            const bool      isPng =
                encoded.size() >= AssetPreview::PNG_HEADER_SIZE &&
                std::memcmp(encoded.data(), AssetPreview::PNG_SIGNATURE, sizeof(AssetPreview::PNG_SIGNATURE)) == 0;
            const bool bPng = static_cast<bool>(isPng);

            if (bPng)
            {
                try
                {
                    image = std::make_shared<Image>(encoded, ImageVendor::Png);
                }
                catch (...)
                {
                    return nullptr;
                }
            }

            if (!bPng)
            {
                const std::size_t bytes = static_cast<std::size_t>(width) * static_cast<std::size_t>(height) *
                                          static_cast<std::size_t>(AssetPreview::CHANNELS);
                if (encoded.size() < bytes)
                {
                    return nullptr;
                }

                image = std::make_shared<Image>(encoded.data(),
                                                width,
                                                height,
                                                AssetPreview::CHANNELS,
                                                AssetPreview::CHANNELS);
            }

            if (!image || image->getPixels() == nullptr)
            {
                return nullptr;
            }

            std::unique_ptr<AssetPreview> result = std::make_unique<AssetPreview>();
            result->path                         = inAsset;
            result->type  = getTypeFromTag(Xml::getAttribute(AssetPreview::TYPE_ATTRIBUTE_NAME, inNode));
            result->image = image;

            return result;
        }

        String AssetPreview::sTextureIdOf(const FileSystem::Path& inAsset)
        {
            String result = TEXTURE_PREFIX;
            result.append(inAsset.lexicallyNormal().toString());

            return result;
        }

        FileSystem::Path AssetPreview::sTrackPath()
        {
            return FileSystem::Path(TRACK_PATH);
        }

        String AssetPreview::sEventName(AssetType inType, bool bInShouldBake)
        {
            String       result = EVENT_PREFIX;
            const String type   = toString(inType);
            result.append(type.isEmpty() ? "Undefined" : type);
            if (bInShouldBake)
            {
                result.append(EVENT_BAKE_SUFFIX);
            }

            return result;
        }

        static Vec3 cameraHint(const Vec3& inFrom)
        {
            Vec3 hint = inFrom;
            if (hint.z <= AssetPreview::EXTENT_EPSILON)
            {
                const float horiz     = std::sqrt(hint.x * hint.x + hint.y * hint.y);
                const float viewHoriz = std::sqrt(AssetPreview::VIEW_DIRECTION.x * AssetPreview::VIEW_DIRECTION.x +
                                                  AssetPreview::VIEW_DIRECTION.y * AssetPreview::VIEW_DIRECTION.y);
                const bool  bHorizExtentEpsilon =
                    static_cast<bool>(horiz > AssetPreview::EXTENT_EPSILON && viewHoriz > AssetPreview::EXTENT_EPSILON);

                if (bHorizExtentEpsilon)
                {
                    hint.z = (-AssetPreview::VIEW_DIRECTION.z / viewHoriz) * horiz;
                }

                if (!bHorizExtentEpsilon)
                {
                    hint = AssetPreview::VIEW_DIRECTION * -1.0f;
                }
            }

            if (hint.dot(hint) <= AssetPreview::EXTENT_EPSILON)
            {
                hint = AssetPreview::VIEW_DIRECTION * -1.0f;
            }

            return hint;
        }

        float AssetPreview::sCameraDistance(float inRadius, float inFieldOfView, float inAspectRatio)
        {
            if (inRadius <= EXTENT_EPSILON)
            {
                return START_DISTANCE;
            }

            const float half   = std::tan(std::max(inFieldOfView, 1.0f) * 0.5f * Math::DEG_TO_RAD);
            const float aspect = inAspectRatio > 0.0f ? inAspectRatio : 1.0f;
            const float limit  = half * std::min(1.0f, aspect);
            if (limit <= EXTENT_EPSILON)
            {
                return START_DISTANCE;
            }

            return inRadius / (CAMERA_FIT * limit);
        }

        Vec3 AssetPreview::sCameraStart(const Vec3& inTarget, const Vec3& inFrom)
        {
            return sCameraStart(inTarget, inFrom, START_DISTANCE);
        }

        Vec3 AssetPreview::sCameraStart(const Vec3& inTarget, const Vec3& inFrom, float inDistance)
        {
            return inTarget + cameraHint(inFrom).normalize() * std::max(inDistance, EXTENT_EPSILON);
        }

        static void previewCamera(Vec3& outViewDir, Vec3& outRight, Vec3& outUp, Vec3& outLight)
        {
            outViewDir = AssetPreview::VIEW_DIRECTION.normalize();
            outRight   = outViewDir.cross(Vec3::sUp());
            if (outRight.dot(outRight) < AssetPreview::NORMAL_EPSILON)
            {
                outRight = Vec3::sRight();
            }

            outRight = outRight.normalize();
            outUp    = outRight.cross(outViewDir).normalize();
            outLight = AssetPreview::LIGHT_DIRECTION.normalize();
        }

        std::unique_ptr<AssetPreview> AssetPreview::sCreate(const FileSystem::Path& inAsset,
                                                            AssetType               inType,
                                                            const Image&            inImage)
        {
            if (inImage.getPixels() == nullptr || inImage.getWidth() <= 0 || inImage.getHeight() <= 0)
            {
                return nullptr;
            }

            std::vector<unsigned char> pixels(static_cast<std::size_t>(SIZE) * static_cast<std::size_t>(SIZE) *
                                              static_cast<std::size_t>(CHANNELS));
            inImage.blit(pixels.data(), SIZE, SIZE, 0);

            std::unique_ptr<AssetPreview> result = std::make_unique<AssetPreview>();
            result->path                         = inAsset;
            result->type                         = inType;
            result->image = std::make_shared<Image>(pixels.data(), SIZE, SIZE, CHANNELS, CHANNELS);

            return result;
        }

        static void sampleCubemap(const std::vector<Image::Instance>& inFaces,
                                  const Vec3&                         inDirection,
                                  unsigned char*                      outRgba)
        {
            writeRgba(outRgba, AssetPreview::BACKGROUND_COLOR);

            if (inFaces.empty())
            {
                return;
            }

            Vec3 direction = inDirection;
            if (direction.dot(direction) < AssetPreview::EXTENT_EPSILON)
            {
                return;
            }

            direction = direction.normalize();

            if (inFaces.size() == 1)
            {
                const Image::Instance& image = inFaces.front();
                if (!image || image->getPixels() == nullptr || image->getWidth() <= 0 || image->getHeight() <= 0)
                {
                    return;
                }

                const float yaw   = std::atan2(direction.x, direction.y);
                const float pitch = std::asin(std::clamp(direction.z, -1.0f, 1.0f));
                float       u     = yaw * 0.15915494309f + AssetPreview::HALF;
                float       v     = AssetPreview::HALF - pitch * 0.31830988618f;
                u                 = u - std::floor(u);
                v                 = std::clamp(v, 0.0f, 1.0f);

                const int           width    = image->getWidth();
                const int           height   = image->getHeight();
                const int           channels = std::max(1, image->getChannel());
                const int           x = std::clamp(static_cast<int>(u * static_cast<float>(width - 1)), 0, width - 1);
                const int           y = std::clamp(static_cast<int>(v * static_cast<float>(height - 1)), 0, height - 1);
                const Image::Pixels pixels = image->getPixels();
                const std::size_t   offset =
                    ((static_cast<std::size_t>(y) * static_cast<std::size_t>(width)) + static_cast<std::size_t>(x)) *
                    static_cast<std::size_t>(channels);

                outRgba[0] = pixels[offset];
                outRgba[1] = channels > 1 ? pixels[offset + 1] : pixels[offset];
                outRgba[2] = channels > 2 ? pixels[offset + 2] : pixels[offset];
                outRgba[3] = 255;

                return;
            }

            const float absX = std::fabs(direction.x);
            const float absY = std::fabs(direction.y);
            const float absZ = std::fabs(direction.z);

            int   face = 0;
            float sc   = 0.0f;
            float tc   = 0.0f;
            float ma   = absX;

            const bool bDominantX = static_cast<bool>(absX >= absY && absX >= absZ);

            if (bDominantX)
            {
                face = direction.x >= 0.0f ? 0 : 1;
                ma   = absX;
                sc   = direction.x >= 0.0f ? -direction.z : direction.z;
                tc   = -direction.y;
            }

            const bool bDominantY = !bDominantX && (absY >= absZ);

            if (bDominantY)
            {
                face = direction.y >= 0.0f ? 2 : 3;
                ma   = absY;
                sc   = direction.x;
                tc   = direction.y >= 0.0f ? direction.z : -direction.z;
            }

            if (!bDominantX && !bDominantY)
            {
                face = direction.z >= 0.0f ? 4 : 5;
                ma   = absZ;
                sc   = direction.z >= 0.0f ? direction.x : -direction.x;
                tc   = -direction.y;
            }

            const Image::Instance& image = inFaces.at(std::min(static_cast<std::size_t>(face), inFaces.size() - 1));
            if (!image || image->getPixels() == nullptr || image->getWidth() <= 0 || image->getHeight() <= 0)
            {
                return;
            }

            const int           width    = image->getWidth();
            const int           height   = image->getHeight();
            const int           channels = std::max(1, image->getChannel());
            const float         u        = ((sc / ma) + 1.0f) * AssetPreview::HALF;
            const float         v        = ((tc / ma) + 1.0f) * AssetPreview::HALF;
            const int           x = std::clamp(static_cast<int>(u * static_cast<float>(width - 1)), 0, width - 1);
            const int           y = std::clamp(static_cast<int>(v * static_cast<float>(height - 1)), 0, height - 1);
            const Image::Pixels pixels = image->getPixels();
            const std::size_t   offset =
                ((static_cast<std::size_t>(y) * static_cast<std::size_t>(width)) + static_cast<std::size_t>(x)) *
                static_cast<std::size_t>(channels);

            outRgba[0] = pixels[offset];
            outRgba[1] = channels > 1 ? pixels[offset + 1] : pixels[offset];
            outRgba[2] = channels > 2 ? pixels[offset + 2] : pixels[offset];
            outRgba[3] = 255;
        }

        static void appendUnitCube(Vertex::List& outVertices, Vertex::Indices& outIndices)
        {
            const Vertex::Index       base    = static_cast<Vertex::Index>(outVertices.size());
            const std::array<Vec3, 8> corners = {Vec3(-1.0f, -1.0f, -1.0f),
                                                 Vec3(1.0f, -1.0f, -1.0f),
                                                 Vec3(1.0f, 1.0f, -1.0f),
                                                 Vec3(-1.0f, 1.0f, -1.0f),
                                                 Vec3(-1.0f, -1.0f, 1.0f),
                                                 Vec3(1.0f, -1.0f, 1.0f),
                                                 Vec3(1.0f, 1.0f, 1.0f),
                                                 Vec3(-1.0f, 1.0f, 1.0f)};

            for (const Vec3& corner : corners)
            {
                Vertex vertex;
                vertex.position = corner;
                outVertices.push_back(vertex);
            }

            const std::array<Vertex::Index, 36> faces = {1, 2, 6, 1, 6, 5, 0, 4, 7, 0, 7, 3, 3, 7, 6, 3, 6, 2,
                                                         0, 1, 5, 0, 5, 4, 4, 5, 6, 4, 6, 7, 0, 3, 2, 0, 2, 1};

            for (const Vertex::Index index : faces)
            {
                outIndices.push_back(base + index);
            }
        }

        static Color::Rgba sampleImage(const Image::Instance& inImage, const Vec2& inUv)
        {
            if (!inImage || inImage->getPixels() == nullptr || inImage->getWidth() <= 0 || inImage->getHeight() <= 0)
            {
                return AssetPreview::CLAY_COLOR;
            }

            const float u = inUv.x - std::floor(inUv.x);
            const float v = inUv.y - std::floor(inUv.y);

            const int width    = inImage->getWidth();
            const int height   = inImage->getHeight();
            const int channels = std::max(1, inImage->getChannel());
            const int x        = std::clamp(static_cast<int>(u * static_cast<float>(width - 1)), 0, width - 1);
            const int y        = std::clamp(static_cast<int>(v * static_cast<float>(height - 1)), 0, height - 1);

            const Image::Pixels pixels = inImage->getPixels();
            const std::size_t   offset =
                ((static_cast<std::size_t>(y) * static_cast<std::size_t>(width)) + static_cast<std::size_t>(x)) *
                static_cast<std::size_t>(channels);

            return Color::Rgba(pixels[offset],
                               channels > 1 ? pixels[offset + 1] : pixels[offset],
                               channels > 2 ? pixels[offset + 2] : pixels[offset],
                               channels > 3 ? pixels[offset + 3] : 255);
        }

        static std::unique_ptr<AssetPreview> rasterPreview(const FileSystem::Path&             inAsset,
                                                           AssetType                           inType,
                                                           std::vector<PreviewGeometryBatch>   inBatches,
                                                           const std::vector<Image::Instance>& inFaces)
        {
            if (inAsset.isEmpty())
            {
                return nullptr;
            }

            for (PreviewGeometryBatch& batch : inBatches)
            {
                if (batch.indices.empty() && !batch.vertices.empty())
                {
                    batch.indices.resize(batch.vertices.size());
                    for (Vertex::Index i = 0; i < static_cast<Vertex::Index>(batch.vertices.size()); i++)
                    {
                        batch.indices[i] = i;
                    }
                }
            }

            bool hasGeometry = false;
            for (const PreviewGeometryBatch& batch : inBatches)
            {
                if (!batch.vertices.empty() && batch.indices.size() >= 3)
                {
                    hasGeometry = true;

                    break;
                }
            }

            if (!hasGeometry)
            {
                if (inType != AssetType::Sky && inFaces.empty())
                {
                    return nullptr;
                }

                inBatches.clear();
                PreviewGeometryBatch batch;
                appendUnitCube(batch.vertices, batch.indices);
                inBatches.push_back(std::move(batch));
            }

            Vec3 viewDir;
            Vec3 right;
            Vec3 up;
            Vec3 light;
            previewCamera(viewDir, right, up, light);

            Vec3 minPosition = Vec3::sZero();
            Vec3 maxPosition = Vec3::sZero();
            bool bHasBounds  = false;
            for (const PreviewGeometryBatch& batch : inBatches)
            {
                for (const Vertex& vertex : batch.vertices)
                {
                    if (!bHasBounds)
                    {
                        minPosition = vertex.position;
                        maxPosition = vertex.position;
                        bHasBounds  = true;

                        continue;
                    }

                    minPosition = minPosition.min(vertex.position);
                    maxPosition = maxPosition.max(vertex.position);
                }
            }

            if (!bHasBounds)
            {
                return nullptr;
            }

            const Vec3 center = (minPosition + maxPosition) * AssetPreview::HALF;
            const Vec3 extent = maxPosition - minPosition;
            if (extent.dot(extent) <= AssetPreview::EXTENT_EPSILON)
            {
                return nullptr;
            }

            Vec2 min(std::numeric_limits<float>::max(), std::numeric_limits<float>::max());
            Vec2 max(std::numeric_limits<float>::lowest(), std::numeric_limits<float>::lowest());

            std::vector<std::vector<Vec3>> projectedBatches(inBatches.size());
            for (std::size_t batchIndex = 0; batchIndex < inBatches.size(); batchIndex++)
            {
                const PreviewGeometryBatch& batch = inBatches.at(batchIndex);
                projectedBatches[batchIndex].resize(batch.vertices.size());

                for (std::size_t i = 0; i < batch.vertices.size(); i++)
                {
                    const Vec3 offset                 = batch.vertices.at(i).position - center;
                    projectedBatches[batchIndex][i].x = offset.dot(right);
                    projectedBatches[batchIndex][i].y = offset.dot(up);
                    projectedBatches[batchIndex][i].z = offset.dot(viewDir);
                    min.x                             = std::min(min.x, projectedBatches[batchIndex][i].x);
                    max.x                             = std::max(max.x, projectedBatches[batchIndex][i].x);
                    min.y                             = std::min(min.y, projectedBatches[batchIndex][i].y);
                    max.y                             = std::max(max.y, projectedBatches[batchIndex][i].y);
                }
            }

            const Vec2  span(std::max(max.x - min.x, AssetPreview::AREA_EPSILON),
                             std::max(max.y - min.y, AssetPreview::AREA_EPSILON));
            const float scale =
                (static_cast<float>(AssetPreview::SIZE) * AssetPreview::GEOMETRY_FIT) / std::max(span.x, span.y);
            const Vec2 mid    = (min + max) * Vec2(AssetPreview::HALF);
            const Vec2 origin = Vec2(static_cast<float>(AssetPreview::SIZE) * AssetPreview::HALF) - (mid * scale);

            const std::size_t pixelCount =
                static_cast<std::size_t>(AssetPreview::SIZE) * static_cast<std::size_t>(AssetPreview::SIZE);
            std::vector<unsigned char> pixels(pixelCount * static_cast<std::size_t>(AssetPreview::CHANNELS), 0);
            std::vector<float>         depth(pixelCount, std::numeric_limits<float>::max());

            auto edge = [](const Vec2& inA, const Vec2& inB, const Vec2& inC)
            { return ((inC.x - inA.x) * (inB.y - inA.y)) - ((inC.y - inA.y) * (inB.x - inA.x)); };

            for (std::size_t batchIndex = 0; batchIndex < inBatches.size(); batchIndex++)
            {
                const PreviewGeometryBatch& batch         = inBatches.at(batchIndex);
                const std::vector<Vec3>&    projected     = projectedBatches.at(batchIndex);
                const std::size_t           triangleCount = batch.indices.size() / 3;
                if (batch.vertices.empty() || triangleCount == 0)
                {
                    continue;
                }

                for (std::size_t triangle = 0; triangle < triangleCount; triangle++)
                {
                    const Vertex::Index i0 = batch.indices.at((triangle * 3) + 0);
                    const Vertex::Index i1 = batch.indices.at((triangle * 3) + 1);
                    const Vertex::Index i2 = batch.indices.at((triangle * 3) + 2);
                    if (i0 >= batch.vertices.size() || i1 >= batch.vertices.size() || i2 >= batch.vertices.size())
                    {
                        continue;
                    }

                    const Vec3& a = projected.at(i0);
                    const Vec3& b = projected.at(i1);
                    const Vec3& c = projected.at(i2);

                    const Vec2  screenA((a.x * scale) + origin.x, origin.y + (a.y * scale));
                    const Vec2  screenB((b.x * scale) + origin.x, origin.y + (b.y * scale));
                    const Vec2  screenC((c.x * scale) + origin.x, origin.y + (c.y * scale));
                    const float area = edge(screenA, screenB, screenC);
                    if (std::fabs(area) < AssetPreview::AREA_EPSILON)
                    {
                        continue;
                    }

                    Vec3 normal =
                        batch.vertices.at(i0).normal + batch.vertices.at(i1).normal + batch.vertices.at(i2).normal;
                    if (normal.dot(normal) < AssetPreview::NORMAL_EPSILON)
                    {
                        const Vec3 e0 = batch.vertices.at(i1).position - batch.vertices.at(i0).position;
                        const Vec3 e1 = batch.vertices.at(i2).position - batch.vertices.at(i0).position;
                        normal        = e0.cross(e1);
                    }

                    if (normal.dot(normal) < AssetPreview::NORMAL_EPSILON)
                    {
                        continue;
                    }

                    normal = normal.normalize();
                    const float shade =
                        AssetPreview::SHADE_MIN + (AssetPreview::SHADE_RANGE * std::abs(normal.dot(light)));

                    const int minPx =
                        std::max(0, static_cast<int>(std::floor(std::min({screenA.x, screenB.x, screenC.x}))));
                    const int maxPx =
                        std::min(AssetPreview::SIZE - 1,
                                 static_cast<int>(std::ceil(std::max({screenA.x, screenB.x, screenC.x}))));
                    const int minPy =
                        std::max(0, static_cast<int>(std::floor(std::min({screenA.y, screenB.y, screenC.y}))));
                    const int maxPy =
                        std::min(AssetPreview::SIZE - 1,
                                 static_cast<int>(std::ceil(std::max({screenA.y, screenB.y, screenC.y}))));

                    for (int py = minPy; py <= maxPy; py++)
                    {
                        for (int px = minPx; px <= maxPx; px++)
                        {
                            const Vec2  sample(static_cast<float>(px) + AssetPreview::PIXEL_CENTER,
                                               static_cast<float>(py) + AssetPreview::PIXEL_CENTER);
                            const float w0 = edge(screenB, screenC, sample);
                            const float w1 = edge(screenC, screenA, sample);
                            const float w2 = edge(screenA, screenB, sample);
                            if ((w0 * area) < 0.0f || (w1 * area) < 0.0f || (w2 * area) < 0.0f)
                            {
                                continue;
                            }

                            const float       z = ((a.z * w0) + (b.z * w1) + (c.z * w2)) / area;
                            const std::size_t index =
                                (static_cast<std::size_t>(py) * static_cast<std::size_t>(AssetPreview::SIZE)) +
                                static_cast<std::size_t>(px);
                            if (z >= depth.at(index))
                            {
                                continue;
                            }

                            depth[index] = z;

                            if (!inFaces.empty() && !batch.texture)
                            {
                                const Vec3 position =
                                    ((batch.vertices.at(i0).position * w0) + (batch.vertices.at(i1).position * w1) +
                                     (batch.vertices.at(i2).position * w2)) /
                                    area;
                                unsigned char color[AssetPreview::CHANNELS] = {};
                                sampleCubemap(inFaces, position, color);
                                color[3] = 255;
                                writeRgba(pixels, index, color);

                                continue;
                            }

                            Color::Rgba albedo = AssetPreview::CLAY_COLOR;
                            if (batch.texture)
                            {
                                const Vec2  uv0     = batch.vertices.at(i0).uv;
                                const Vec2  uv1     = batch.vertices.at(i1).uv;
                                const Vec2  uv2     = batch.vertices.at(i2).uv;
                                const float invArea = 1.0f / area;
                                const Vec2  uv      = ((uv0 * w0) + (uv1 * w1) + (uv2 * w2)) * invArea;
                                albedo              = sampleImage(batch.texture, uv);
                            }

                            Color::Rgba lit = scaledRgb(albedo, shade);
                            if (!inFaces.empty())
                            {
                                Vec3       sampleNormal = (batch.vertices.at(i0).normal * w0) +
                                                          (batch.vertices.at(i1).normal * w1) +
                                                          (batch.vertices.at(i2).normal * w2);
                                const bool bSampleNormalNormalEpsilon =
                                    static_cast<bool>(sampleNormal.dot(sampleNormal) < AssetPreview::NORMAL_EPSILON);

                                if (bSampleNormalNormalEpsilon)
                                {
                                    sampleNormal = normal;
                                }

                                if (!bSampleNormalNormalEpsilon)
                                {
                                    sampleNormal = sampleNormal.normalize();
                                }

                                unsigned char environment[AssetPreview::CHANNELS] = {};
                                sampleCubemap(inFaces, sampleNormal, environment);
                                const float envWeight = 0.35f;
                                lit = Color::Rgba(static_cast<std::uint8_t>(
                                                      std::clamp((static_cast<float>(lit.r) * (1.0f - envWeight)) +
                                                                     (static_cast<float>(environment[0]) * envWeight),
                                                                 0.0f,
                                                                 AssetPreview::CHANNEL_MAX)),
                                                  static_cast<std::uint8_t>(
                                                      std::clamp((static_cast<float>(lit.g) * (1.0f - envWeight)) +
                                                                     (static_cast<float>(environment[1]) * envWeight),
                                                                 0.0f,
                                                                 AssetPreview::CHANNEL_MAX)),
                                                  static_cast<std::uint8_t>(
                                                      std::clamp((static_cast<float>(lit.b) * (1.0f - envWeight)) +
                                                                     (static_cast<float>(environment[2]) * envWeight),
                                                                 0.0f,
                                                                 AssetPreview::CHANNEL_MAX)),
                                                  albedo.a);
                            }

                            writeRgba(pixels, index, lit);
                        }
                    }
                }
            }

            std::unique_ptr<AssetPreview> result = std::make_unique<AssetPreview>();
            result->path                         = inAsset;
            result->type                         = inType;
            result->image                        = std::make_shared<Image>(pixels.data(),
                                                                           AssetPreview::SIZE,
                                                                           AssetPreview::SIZE,
                                                                           AssetPreview::CHANNELS,
                                                                           AssetPreview::CHANNELS);

            return result;
        }

        std::unique_ptr<AssetPreview> AssetPreview::sCreateFromGeometry(
            const FileSystem::Path&                  inAsset,
            const std::vector<PreviewGeometryBatch>& inBatches,
            const std::vector<Image::Instance>&      inFaces)
        {
            AssetType type = getTypeFromExtension(inAsset);
            if (type == AssetType::Undefined)
            {
                type = AssetType::Mesh;
            }

            return rasterPreview(inAsset, type, inBatches, inFaces);
        }

        std::unique_ptr<AssetPreview> AssetPreview::sCreateFromGeometry(const FileSystem::Path&             inAsset,
                                                                        const Vertex::List&                 inVertices,
                                                                        const Vertex::Indices&              inIndices,
                                                                        const Image::Instance&              inTexture,
                                                                        const std::vector<Image::Instance>& inFaces)
        {
            PreviewGeometryBatch batch;
            batch.vertices = inVertices;
            batch.indices  = inIndices;
            batch.texture  = inTexture;

            return sCreateFromGeometry(inAsset, std::vector<PreviewGeometryBatch>{std::move(batch)}, inFaces);
        }

        std::unique_ptr<AssetPreview> AssetPreview::sCreateFromSky(const FileSystem::Path&             inAsset,
                                                                   const Vertex::List&                 inVertices,
                                                                   const Vertex::Indices&              inIndices,
                                                                   const std::vector<Image::Instance>& inFaces)
        {
            PreviewGeometryBatch batch;
            batch.vertices = inVertices;
            batch.indices  = inIndices;

            return rasterPreview(inAsset, AssetType::Sky, {std::move(batch)}, inFaces);
        }

        std::unique_ptr<AssetPreview> AssetPreview::sCreateFromFont(const FileSystem::Path& inAsset,
                                                                    const FontFamily&       inFamily,
                                                                    const String&           inLabel)
        {
            if (inAsset.isEmpty())
            {
                return nullptr;
            }

            String label = inLabel.trim();
            if (label.isEmpty())
            {
                label = inFamily.getFamily();
            }

            if (label.isEmpty())
            {
                label = inFamily.getName();
            }

            if (label.isEmpty())
            {
                label = inAsset.stem().toString();
            }

            auto appendGlyph = [&](std::vector<Vec2>&          outPoints,
                                   std::vector<Vertex::Index>& outIndices,
                                   const FontGlyph&            inGlyph,
                                   float                       inCursor)
            {
                if (inGlyph.vertices.empty())
                {
                    return false;
                }

                const Vertex::Index base = static_cast<Vertex::Index>(outPoints.size());
                for (const Vertex& vertex : inGlyph.vertices)
                {
                    outPoints.push_back({-(vertex.position.x + inCursor), -vertex.position.y});
                }

                const bool bIndicesEmpty = static_cast<bool>(inGlyph.indices.empty());

                if (bIndicesEmpty)
                {
                    for (Vertex::Index i = 0; i < static_cast<Vertex::Index>(inGlyph.vertices.size()); i++)
                    {
                        outIndices.push_back(base + i);
                    }
                }

                if (!bIndicesEmpty)
                {
                    for (const Vertex::Index index : inGlyph.indices)
                    {
                        outIndices.push_back(base + index);
                    }
                }

                return true;
            };

            auto layout = [&](const std::vector<char32_t>& inCodes)
            {
                std::vector<Vec2>          points   = {};
                std::vector<Vertex::Index> indices  = {};
                float                      cursor   = 0.0f;
                char32_t                   previous = 0;

                for (char32_t code : inCodes)
                {
                    if (previous != 0)
                    {
                        cursor += inFamily.getKerning(previous, code);
                    }

                    if (!inFamily.hasGlyph(code))
                    {
                        if (code == U' ')
                        {
                            cursor += SPACE_ADVANCE;
                        }

                        previous = code;

                        continue;
                    }

                    const FontGlyph& glyph = inFamily.getGlyph(code);
                    appendGlyph(points, indices, glyph, cursor);
                    cursor += glyph.advance;
                    previous = code;
                }

                return std::make_pair(std::move(points), std::move(indices));
            };

            std::vector<char32_t>                                   codes = label.toUnicode();
            std::pair<std::vector<Vec2>, std::vector<unsigned int>> mesh  = layout(codes);
            if (mesh.first.empty() || mesh.second.size() < 3)
            {
                codes = {'A', 'a'};
                mesh  = layout(codes);
            }

            if (mesh.first.empty() || mesh.second.size() < 3)
            {
                codes.clear();
                for (char32_t code = U'A'; code <= U'Z' && codes.size() < FONT_FALLBACK_COUNT; code++)
                {
                    if (inFamily.hasGlyph(code))
                    {
                        codes.push_back(code);
                    }
                }

                mesh = layout(codes);
            }

            if (mesh.first.empty() || mesh.second.size() < 3)
            {
                codes.clear();
                for (const auto& entry : inFamily.getGlyphs())
                {
                    if (entry.second.vertices.empty())
                    {
                        continue;
                    }

                    codes.push_back(entry.first);
                    if (codes.size() >= FONT_FALLBACK_COUNT)
                    {
                        break;
                    }
                }

                mesh = layout(codes);
            }

            if (mesh.first.empty() || mesh.second.size() < 3)
            {
                return nullptr;
            }

            const std::vector<Vec2>&          points  = mesh.first;
            const std::vector<Vertex::Index>& indices = mesh.second;

            Vec2 min = {points.front().x, points.front().y};
            Vec2 max = {min.x, min.y};
            for (const Vec2& point : points)
            {
                min.x = std::min(min.x, point.x);
                max.x = std::max(max.x, point.x);
                min.y = std::min(min.y, point.y);
                max.y = std::max(max.y, point.y);
            }

            const Vec2  span(std::max(max.x - min.x, AREA_EPSILON), std::max(max.y - min.y, AREA_EPSILON));
            const float scale  = (static_cast<float>(SIZE) * GLYPH_FIT) / std::max(span.x, span.y);
            const Vec2  mid    = (min + max) * Vec2(HALF);
            const Vec2  origin = Vec2(static_cast<float>(SIZE) * HALF) - (mid * scale);

            const std::size_t          pixelCount = static_cast<std::size_t>(SIZE) * static_cast<std::size_t>(SIZE);
            std::vector<unsigned char> pixels(pixelCount * static_cast<std::size_t>(CHANNELS), 0);

            fillBackground(pixels);

            auto edge = [](const Vec2& inA, const Vec2& inB, const Vec2& inC)
            { return ((inC.x - inA.x) * (inB.y - inA.y)) - ((inC.y - inA.y) * (inB.x - inA.x)); };

            const std::size_t triangleCount = indices.size() / 3;
            for (std::size_t triangle = 0; triangle < triangleCount; triangle++)
            {
                const Vertex::Index i0 = indices.at((triangle * 3) + 0);
                const Vertex::Index i1 = indices.at((triangle * 3) + 1);
                const Vertex::Index i2 = indices.at((triangle * 3) + 2);
                if (i0 >= points.size() || i1 >= points.size() || i2 >= points.size())
                {
                    continue;
                }

                const Vec2  screenA((points.at(i0).x * scale) + origin.x, origin.y + (points.at(i0).y * scale));
                const Vec2  screenB((points.at(i1).x * scale) + origin.x, origin.y + (points.at(i1).y * scale));
                const Vec2  screenC((points.at(i2).x * scale) + origin.x, origin.y + (points.at(i2).y * scale));
                const float area = edge(screenA, screenB, screenC);
                if (std::fabs(area) < AREA_EPSILON)
                {
                    continue;
                }

                const int minPx =
                    std::max(0, static_cast<int>(std::floor(std::min({screenA.x, screenB.x, screenC.x}))));
                const int maxPx =
                    std::min(SIZE - 1, static_cast<int>(std::ceil(std::max({screenA.x, screenB.x, screenC.x}))));
                const int minPy =
                    std::max(0, static_cast<int>(std::floor(std::min({screenA.y, screenB.y, screenC.y}))));
                const int maxPy =
                    std::min(SIZE - 1, static_cast<int>(std::ceil(std::max({screenA.y, screenB.y, screenC.y}))));

                for (int py = minPy; py <= maxPy; py++)
                {
                    for (int px = minPx; px <= maxPx; px++)
                    {
                        const Vec2  sample(static_cast<float>(px) + AssetPreview::PIXEL_CENTER,
                                           static_cast<float>(py) + AssetPreview::PIXEL_CENTER);
                        const float w0 = edge(screenB, screenC, sample);
                        const float w1 = edge(screenC, screenA, sample);
                        const float w2 = edge(screenA, screenB, sample);
                        if ((w0 * area) < 0.0f || (w1 * area) < 0.0f || (w2 * area) < 0.0f)
                        {
                            continue;
                        }

                        const std::size_t index = (static_cast<std::size_t>(py) * static_cast<std::size_t>(SIZE)) +
                                                  static_cast<std::size_t>(px);
                        writeRgba(pixels, index, FOREGROUND_COLOR);
                    }
                }
            }

            std::unique_ptr<AssetPreview> result = std::make_unique<AssetPreview>();
            result->path                         = inAsset;
            result->type                         = AssetType::Font;
            result->image = std::make_shared<Image>(pixels.data(), SIZE, SIZE, CHANNELS, CHANNELS);

            return result;
        }

        std::unique_ptr<AssetPreview> AssetPreview::sCreateFromSound(const FileSystem::Path&           inAsset,
                                                                     const std::vector<unsigned char>& inData)
        {
            if (inData.empty())
            {
                return nullptr;
            }

            auto readU16 = [](const unsigned char* inBytes)
            { return static_cast<std::uint16_t>(inBytes[0] | (static_cast<std::uint16_t>(inBytes[1]) << 8)); };
            auto readU32 = [](const unsigned char* inBytes)
            {
                return static_cast<std::uint32_t>(inBytes[0] | (static_cast<std::uint32_t>(inBytes[1]) << 8) |
                                                  (static_cast<std::uint32_t>(inBytes[2]) << 16) |
                                                  (static_cast<std::uint32_t>(inBytes[3]) << 24));
            };

            std::vector<float>   samples;
            const unsigned char* bytes = inData.data();
            const std::size_t    size  = inData.size();

            if (size >= WAV_HEADER_SIZE && bytes[0] == 'R' && bytes[1] == 'I' && bytes[2] == 'F' && bytes[3] == 'F' &&
                bytes[8] == 'W' && bytes[9] == 'A' && bytes[10] == 'V' && bytes[11] == 'E')
            {
                std::uint16_t        format   = WAV_FORMAT_PCM;
                std::uint16_t        channels = 1;
                std::uint16_t        bits     = WAV_BITS_16;
                const unsigned char* data     = nullptr;
                std::size_t          dataSize = 0;
                std::size_t          offset   = WAV_HEADER_SIZE;

                while (offset + WAV_CHUNK_HEADER_SIZE <= size)
                {
                    const char*         chunkId   = reinterpret_cast<const char*>(bytes + offset);
                    const std::uint32_t chunkSize = readU32(bytes + offset + WAV_CHUNK_SIZE_OFFSET);
                    offset += WAV_CHUNK_HEADER_SIZE;

                    if (offset + chunkSize > size)
                    {
                        break;
                    }

                    const bool bFmtChunk = static_cast<bool>(chunkId[0] == 'f' && chunkId[1] == 'm' &&
                                                             chunkId[2] == 't' && chunkId[3] == ' ');

                    if (bFmtChunk)
                    {
                        if (chunkSize >= WAV_FMT_MIN_SIZE)
                        {
                            format   = readU16(bytes + offset);
                            channels = std::max<std::uint16_t>(1, readU16(bytes + offset + WAV_FMT_CHANNELS_OFFSET));
                            bits     = readU16(bytes + offset + WAV_FMT_BITS_OFFSET);
                        }
                    }

                    const bool bDataChunk = !bFmtChunk && (chunkId[0] == 'd' && chunkId[1] == 'a' &&
                                                           chunkId[2] == 't' && chunkId[3] == 'a');

                    if (bDataChunk)
                    {
                        data     = bytes + offset;
                        dataSize = chunkSize;
                    }

                    offset += chunkSize + (chunkSize & 1);
                }

                const int         bytesPerSample = std::max(1, static_cast<int>(bits / WAV_BITS_PER_BYTE));
                const int         frameSize      = std::max(1, static_cast<int>(channels) * bytesPerSample);
                const std::size_t frames = data && frameSize > 0 ? dataSize / static_cast<std::size_t>(frameSize) : 0;
                samples.reserve(frames);

                for (std::size_t frame = 0; frame < frames; frame++)
                {
                    const unsigned char* cursor = data + (frame * static_cast<std::size_t>(frameSize));
                    float                mixed  = 0.0f;

                    for (std::uint16_t channel = 0; channel < channels; channel++)
                    {
                        const unsigned char* sample = cursor + (channel * bytesPerSample);
                        float                value  = 0.0f;

                        const bool bFormatFloatAndBits32 =
                            static_cast<bool>(format == WAV_FORMAT_FLOAT && bits == WAV_BITS_32);

                        if (bFormatFloatAndBits32)
                        {
                            std::uint32_t bitsValue = readU32(sample);
                            float         decoded   = 0.0f;
                            std::memcpy(&decoded, &bitsValue, sizeof(float));
                            value = decoded;
                        }

                        const bool bBits8 = !bFormatFloatAndBits32 && (bits == WAV_BITS_8);

                        if (bBits8)
                        {
                            value = (static_cast<float>(sample[0]) - WAV_PCM8_BIAS) / WAV_PCM8_BIAS;
                        }

                        const bool bBits16 = !bFormatFloatAndBits32 && !bBits8 && (bits == WAV_BITS_16);

                        if (bBits16)
                        {
                            const std::int16_t decoded =
                                static_cast<std::int16_t>(sample[0] | (static_cast<std::uint16_t>(sample[1]) << 8));
                            value = static_cast<float>(decoded) / WAV_PCM16_SCALE;
                        }

                        const bool bBits24 = !bFormatFloatAndBits32 && !bBits8 && !bBits16 && (bits == WAV_BITS_24);

                        if (bBits24)
                        {
                            std::int32_t decoded = sample[0] | (static_cast<std::int32_t>(sample[1]) << 8) |
                                                   (static_cast<std::int32_t>(sample[2]) << 16);
                            if ((decoded & WAV_PCM24_SIGN) != 0)
                            {
                                decoded |= WAV_PCM24_EXTEND;
                            }
                            value = static_cast<float>(decoded) / WAV_PCM24_SCALE;
                        }

                        const bool bBits32 =
                            !bFormatFloatAndBits32 && !bBits8 && !bBits16 && !bBits24 && (bits == WAV_BITS_32);

                        if (bBits32)
                        {
                            const std::int32_t decoded = static_cast<std::int32_t>(readU32(sample));
                            value                      = static_cast<float>(decoded) / WAV_PCM32_SCALE;
                        }

                        mixed += value;
                    }

                    samples.push_back(mixed / static_cast<float>(channels));
                }
            }

            if (samples.empty())
            {
                samples.reserve(size);
                for (unsigned char byte : inData)
                {
                    samples.push_back((static_cast<float>(byte) - WAV_PCM8_BIAS) / WAV_PCM8_BIAS);
                }
            }

            if (samples.empty())
            {
                return nullptr;
            }

            const std::size_t          pixelCount = static_cast<std::size_t>(SIZE) * static_cast<std::size_t>(SIZE);
            std::vector<unsigned char> pixels(pixelCount * static_cast<std::size_t>(CHANNELS), 0);

            fillBackground(pixels);

            const int mid   = SIZE / 2;
            const int left  = WAVEFORM_MARGIN;
            const int right = SIZE - WAVEFORM_MARGIN;
            for (int x = left; x < right; x++)
            {
                const std::size_t index =
                    (static_cast<std::size_t>(mid) * static_cast<std::size_t>(SIZE)) + static_cast<std::size_t>(x);
                writeRgba(pixels, index, AXIS_COLOR);
            }

            const float       inner     = static_cast<float>(SIZE - (WAVEFORM_MARGIN * 2));
            const int         maxHeight = static_cast<int>(static_cast<float>(SIZE) * WAVEFORM_HEIGHT);
            const std::size_t count     = samples.size();

            for (int x = left; x < right; x++)
            {
                const float       t     = static_cast<float>(x - WAVEFORM_MARGIN) / std::max(inner - 1.0f, 1.0f);
                const std::size_t start = static_cast<std::size_t>(t * static_cast<float>(count));
                const std::size_t end   = std::min(
                    count,
                    static_cast<std::size_t>(((static_cast<float>(x - WAVEFORM_MARGIN + 1) / std::max(inner, 1.0f)) *
                                              static_cast<float>(count)) +
                                             1.0f));

                float peak = 0.0f;
                for (std::size_t i = start; i < end; i++)
                {
                    peak = std::max(peak, std::fabs(samples.at(i)));
                }

                const int height = std::max(1, static_cast<int>(peak * static_cast<float>(maxHeight)));
                const int minY   = std::max(0, mid - height);
                const int maxY   = std::min(SIZE - 1, mid + height);

                for (int y = minY; y <= maxY; y++)
                {
                    const std::size_t index =
                        (static_cast<std::size_t>(y) * static_cast<std::size_t>(SIZE)) + static_cast<std::size_t>(x);
                    writeRgba(pixels, index, FOREGROUND_COLOR);
                }
            }

            std::unique_ptr<AssetPreview> result = std::make_unique<AssetPreview>();
            result->path                         = inAsset;
            result->type                         = AssetType::Sound;
            result->image = std::make_shared<Image>(pixels.data(), SIZE, SIZE, CHANNELS, CHANNELS);

            return result;
        }

        bool AssetPreview::sWrite(XmlNode inRoot, AssetType inType, const Image& inImage)
        {
            if (inRoot.empty())
            {
                return false;
            }

            const std::unique_ptr<AssetPreview> preview = sCreate(FileSystem::Path(), inType, inImage);
            if (!preview || !preview->image || !preview->image->getPixels())
            {
                return false;
            }

            XmlNode node = inRoot.getChild(TAG);
            if (!node.empty())
            {
                inRoot.removeChild(node);
            }

            node = inRoot.prependChild(TAG);
            if (node.empty())
            {
                return false;
            }

            const Image& image = *preview->image;
            Xml::addAttribute(node, TYPE_ATTRIBUTE_NAME, getTypeTag(inType));
            Xml::addAttribute(node, WIDTH_ATTRIBUTE_NAME, String(std::to_string(image.getWidth())));
            Xml::addAttribute(node, HEIGHT_ATTRIBUTE_NAME, String(std::to_string(image.getHeight())));

            Image::Raw encoded = image.encode();
            if (encoded.empty())
            {
                const int           width    = image.getWidth();
                const int           height   = image.getHeight();
                const int           channels = std::max(1, image.getChannel());
                const Image::Pixels pixels   = image.getPixels();
                encoded.assign(pixels,
                               pixels + (static_cast<std::size_t>(width) * static_cast<std::size_t>(height) *
                                         static_cast<std::size_t>(channels)));
            }

            const String payload = Base64::encode(encoded);
            if (payload.isEmpty())
            {
                inRoot.removeChild(node);

                return false;
            }

            Xml::addText(node, payload);

            return true;
        }

        bool AssetPreview::sBake(const FileSystem::Path& inAsset, AssetType inType, const Image& inImage)
        {
            if (inAsset.isEmpty() || !FileSystem::exists(inAsset))
            {
                return false;
            }

            try
            {
                XmlDocument document = Xml::load(inAsset);
                XmlNode     root     = document.getFirstChild();
                if (root.empty() || !sWrite(root, inType, inImage))
                {
                    return false;
                }

                Xml::save(document, inAsset);

                return true;
            }
            catch (const std::exception& exception)
            {
                Log::warning("Failed to bake preview for [%s]: %s", inAsset.toChar(), exception.what());

                return false;
            }
            catch (...)
            {
                Log::warning("Failed to bake preview for [%s]", inAsset.toChar());

                return false;
            }
        }

        std::unique_ptr<AssetPreview> AssetPreview::sRead(const FileSystem::Path& inAsset)
        {
            if (inAsset.isEmpty() || !FileSystem::exists(inAsset))
            {
                return nullptr;
            }

            try
            {
                std::ifstream file(inAsset.toStandard(), std::ios::binary);
                if (!file)
                {
                    return nullptr;
                }

                std::string buffer;
                buffer.reserve(PREVIEW_EXTRACT_LIMIT);

                char chunk[PREVIEW_EXTRACT_CHUNK];
                while (file && buffer.size() < PREVIEW_EXTRACT_LIMIT)
                {
                    file.read(chunk, sizeof(chunk));
                    buffer.append(chunk, static_cast<std::size_t>(file.gcount()));

                    const std::size_t start = buffer.find(OPEN_TAG);
                    if (start == std::string::npos)
                    {
                        continue;
                    }

                    const std::size_t end = buffer.find(CLOSE_TAG, start);
                    if (end == std::string::npos)
                    {
                        continue;
                    }

                    const std::size_t close = end + std::strlen(CLOSE_TAG);
                    XmlDocument       document;
                    if (!document.loadBuffer(buffer.data() + start, close - start))
                    {
                        return nullptr;
                    }

                    return parsePreviewNode(document.getFirstChild(), inAsset);
                }

                return nullptr;
            }
            catch (...)
            {
                return nullptr;
            }
        }

        std::unique_ptr<AssetPreview> AssetPreview::sRead(const XmlNode& inRoot)
        {
            if (inRoot.empty())
            {
                return nullptr;
            }

            if (String(inRoot.getName()).equals(TAG))
            {
                return parsePreviewNode(inRoot, {});
            }

            return parsePreviewNode(inRoot.getChild(TAG), {});
        }

        String AssetPreview::textureId() const
        {
            return sTextureIdOf(path);
        }
    }
}
