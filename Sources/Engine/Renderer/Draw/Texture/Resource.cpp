#include "Chicane/Renderer/Draw/Texture/Resource.hpp"

#include <algorithm>

namespace Chicane
{
    namespace Renderer
    {
        static void accumulateOpacity(
            float inOpacity, DrawTextureFlags& outFlags, DrawTextureFlags inOpaque, DrawTextureFlags inTranslucent
        )
        {
            if (inOpacity >= 0.99f)
            {
                outFlags |= inOpaque;

                return;
            }

            if (inOpacity >= 0.01f)
            {
                outFlags |= inTranslucent;
            }
        }

        static void classifyTextureOpacity(DrawTexture& outDraw, const Image::Instance& inImage)
        {
            outDraw.flags = DrawTextureFlags::None;

            if (!inImage || inImage->getWidth() <= 0 || inImage->getHeight() <= 0)
            {
                outDraw.flags = DrawTextureFlags::OpaqueAlpha | DrawTextureFlags::OpaqueMask;

                return;
            }

            const int width    = inImage->getWidth();
            const int height   = inImage->getHeight();
            const int channels = std::max(1, inImage->getChannel());
            const int count    = width * height;

            if (inImage->isHdr())
            {
                const Image::FloatPixels pixels = inImage->getFloatPixels();

                if (!pixels)
                {
                    outDraw.flags = DrawTextureFlags::OpaqueAlpha | DrawTextureFlags::OpaqueMask;

                    return;
                }

                for (int index = 0; index < count; index++)
                {
                    const int   offset = index * channels;
                    const float mask   = pixels[offset];
                    const float alpha  = channels >= 4 ? pixels[offset + 3] : 1.0f;

                    accumulateOpacity(
                        alpha,
                        outDraw.flags,
                        DrawTextureFlags::OpaqueAlpha,
                        DrawTextureFlags::TranslucentAlpha
                    );
                    accumulateOpacity(
                        mask,
                        outDraw.flags,
                        DrawTextureFlags::OpaqueMask,
                        DrawTextureFlags::TranslucentMask
                    );
                }

                return;
            }

            const Image::Pixels pixels = inImage->getPixels();

            if (!pixels)
            {
                outDraw.flags = DrawTextureFlags::OpaqueAlpha | DrawTextureFlags::OpaqueMask;

                return;
            }

            for (int index = 0; index < count; index++)
            {
                const int   offset = index * channels;
                const float mask   = static_cast<float>(pixels[offset]) / 255.0f;
                const float alpha  = channels >= 4 ? static_cast<float>(pixels[offset + 3]) / 255.0f : 1.0f;

                accumulateOpacity(
                    alpha,
                    outDraw.flags,
                    DrawTextureFlags::OpaqueAlpha,
                    DrawTextureFlags::TranslucentAlpha
                );
                accumulateOpacity(mask, outDraw.flags, DrawTextureFlags::OpaqueMask, DrawTextureFlags::TranslucentMask);
            }
        }

        static void populateDrawTexture(DrawTexture& outDraw, const DrawTextureData& inData)
        {
            outDraw.reference     = inData.reference;
            outDraw.bIsVolatile   = inData.bIsVolatile;
            outDraw.image         = inData.image;
            outDraw.mips          = inData.mips;
            outDraw.bIsStreamable = inData.bIsStreamable;

            if (!outDraw.mips && inData.image)
            {
                outDraw.mips =
                    std::make_shared<ImageMipChain>(Image::sMakeMipChain(*inData.image, TEXTURE_MAX_SIZE, false));
            }

            const bool bMipsAndNotEmpty = static_cast<bool>(outDraw.mips && !outDraw.mips->isEmpty());

            Image::Instance sample = inData.image;

            if (!sample && bMipsAndNotEmpty)
            {
                outDraw.mips->ensureDecoded(0);

                sample = outDraw.mips->decode(0);
            }

            classifyTextureOpacity(outDraw, sample);

            if (bMipsAndNotEmpty)
            {
                outDraw.width  = outDraw.mips->getWidth();
                outDraw.height = outDraw.mips->getHeight();
            }

            const bool bImage = !bMipsAndNotEmpty && (inData.image);

            if (bImage)
            {
                outDraw.width  = static_cast<std::uint32_t>(std::max(0, inData.image->getWidth()));
                outDraw.height = static_cast<std::uint32_t>(std::max(0, inData.image->getHeight()));
            }

            outDraw.residentMinMip = outDraw.getStreamTailMinMip();
            outDraw.desiredMinMip  = outDraw.bIsStreamable ? outDraw.residentMinMip : 0;

            if (outDraw.mips)
            {
                outDraw.mips->ensureDecoded(outDraw.residentMinMip);

                if (Image::Instance image = outDraw.mips->decode(outDraw.residentMinMip))
                {
                    outDraw.image = image;
                }
            }
        }

        bool DrawTextureResource::isEmpty() const
        {
            return m_draws.empty();
        }

        const DrawTexture::List& DrawTextureResource::getDraws() const
        {
            return m_draws;
        }

        Draw::Id DrawTextureResource::findId(const Draw::Reference& inReference)
        {
            if (inReference.isEmpty())
            {
                return Draw::InvalidId;
            }

            for (const DrawTexture& draw : m_draws)
            {
                if (!draw.reference.equals(inReference))
                {
                    continue;
                }

                return draw.id;
            }

            return Draw::InvalidId;
        }

        const DrawTexture& DrawTextureResource::getDraw(const Draw::Reference& inReference)
        {
            const Draw::Id id = findId(inReference);

            if (id <= Draw::InvalidId)
            {
                return DrawTexture::sEmpty();
            }

            return getDraw(id);
        }

        const DrawTexture& DrawTextureResource::getDraw(Draw::Id inId)
        {
            for (const DrawTexture& draw : m_draws)
            {
                if (draw.id != inId)
                {
                    continue;
                }

                return draw;
            }

            return DrawTexture::sEmpty();
        }

        DrawTexture* DrawTextureResource::getDrawMutable(Draw::Id inId)
        {
            for (DrawTexture& draw : m_draws)
            {
                if (draw.id != inId)
                {
                    continue;
                }

                return &draw;
            }

            return nullptr;
        }

        Draw::Id DrawTextureResource::add(const DrawTextureData& inData)
        {
            for (DrawTexture& draw : m_draws)
            {
                if (!draw.reference.equals(inData.reference))
                {
                    continue;
                }

                populateDrawTexture(draw, inData);
                markAsDirty();

                return draw.id;
            }

            DrawTexture draw;
            draw.id = static_cast<Draw::Id>(m_draws.size());
            populateDrawTexture(draw, inData);

            m_draws.push_back(draw);

            markAsDirty();

            return draw.id;
        }

        void DrawTextureResource::reset()
        {
            if (isVolatile())
            {
                m_draws.clear();
                clearHashes();
                markAsDirty();

                return;
            }

            bool bHasVolatile = false;

            for (auto it = m_draws.begin(); it != m_draws.end();)
            {
                if (!it->bIsVolatile)
                {
                    it++;

                    continue;
                }

                bHasVolatile = true;
                it           = m_draws.erase(it);
            }

            if (bHasVolatile)
            {
                markAsDirty();
            }
        }
    }
}
