#include "Chicane/Grid/Component/Image.reflected.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "Chicane/Box/Asset/Preview.hpp"
#include "Chicane/Box/Engine.hpp"
#include "Chicane/Box/Texture.hpp"
#include "Chicane/Grid/Size.hpp"

namespace Chicane
{
    namespace Grid
    {
        Image::Image(const XmlNode& inNode)
            : Container(inNode),
              src(""),
              playbackRate(1.0f),
              m_load(Box::AssetLoad::Full),
              m_previewImage(nullptr),
              m_previewId(""),
              m_texture(nullptr),
              m_frame(0),
              m_elapsed(0.0f)
        {}

        void Image::onRefresh()
        {
            Container::onRefresh();

            if (!hasFlag(ComponentDirty::LaidOut) && !src.isEmpty() &&
                !(m_load == Box::AssetLoad::Preview && !m_previewImage))
            {
                return;
            }

            refreshSource();
            refreshPlaybackRate();
            bindFrame();
        }

        void Image::onTick(float inDeltaTime)
        {
            Container::onTick(inDeltaTime);

            const bool bIsSrcBound       = isReference(getAttribute(SRC_ATTRIBUTE_NAME));
            const bool bIsWaitingPreview = m_load == Box::AssetLoad::Preview && !src.isEmpty() && !m_previewImage;
            const bool bIsAnimated       = m_texture && m_texture->getFrameCount() > 1 && playbackRate != 0.0f;

            if (bIsSrcBound || bIsWaitingPreview)
            {
                refreshSource();
            }

            if (bIsAnimated)
            {
                if (isReference(getAttribute(PLAYBACK_RATE_ATTRIBUTE_NAME)))
                {
                    refreshPlaybackRate();
                }

                advanceFrame(inDeltaTime);
                bindFrame();

                return;
            }

            if (bIsSrcBound || bIsWaitingPreview)
            {
                bindFrame();
            }
        }

        void Image::refreshSize()
        {
            const bool bIsWidthAuto  = style.width.isAuto();
            const bool bIsHeightAuto = style.height.isAuto();

            Container::refreshSize();

            Chicane::Image::Instance frame = m_previewImage;

            if (!frame && m_texture)
            {
                frame = m_texture->getData().lock();
            }

            if (!frame || frame->getWidth() <= 0 || frame->getHeight() <= 0)
            {
                return;
            }

            const float imageWidth  = static_cast<float>(frame->getWidth());
            const float imageHeight = static_cast<float>(frame->getHeight());
            const float aspect      = imageWidth / imageHeight;

            if (bIsWidthAuto && bIsHeightAuto)
            {
                setSize(imageWidth, imageHeight);

                return;
            }

            if (bIsWidthAuto)
            {
                setSize(m_layout.size.y * aspect, m_layout.size.y);

                return;
            }

            if (bIsHeightAuto)
            {
                setSize(m_layout.size.x, m_layout.size.x / aspect);
            }
        }

        void Image::refreshSource()
        {
            refreshLoad();

            const String parsed = parseText(getAttribute(SRC_ATTRIBUTE_NAME)).trim();

            if (!parsed.equals(src))
            {
                src            = parsed;
                m_previewImage = nullptr;
                m_previewId    = "";
                m_texture      = nullptr;
                m_frame        = 0;
                m_elapsed      = 0.0f;
            }

            if (src.isEmpty())
            {
                m_previewImage = nullptr;
                m_previewId    = "";
                m_texture      = nullptr;

                return;
            }

            Chicane::Box::Engine* box = getBox();

            if (!box)
            {
                return;
            }

            if (m_load == Box::AssetLoad::Preview)
            {
                m_texture = nullptr;

                box->requestPreview(src);

                {
                    const Box::AssetPreview* preview = box->findPreview(src);

                    const bool bHasPreview = static_cast<bool>(preview);

                    if (bHasPreview)
                    {
                        m_previewImage = preview->image;
                        m_previewId    = preview->textureId();
                    }

                    if (!bHasPreview)
                    {
                        m_previewImage = nullptr;
                        m_previewId    = "";
                    }
                }

                return;
            }

            m_previewImage = nullptr;
            m_previewId    = "";

            if (m_texture)
            {
                return;
            }

            const bool bSrcEndsExtension = static_cast<bool>(src.endsWith(Box::Texture::EXTENSION));

            if (bSrcEndsExtension)
            {
                m_texture = box->load<Box::Texture>(src);
            }

            if (!bSrcEndsExtension)
            {
                m_texture = box->getById<Box::Texture>(src);
            }
        }

        void Image::refreshLoad()
        {
            const String parsed = parseText(getAttribute(LOAD_ATTRIBUTE_NAME)).trim();

            if (parsed.equals("Preview", "preview"))
            {
                m_load = Box::AssetLoad::Preview;

                return;
            }

            if (parsed.equals("Header", "header"))
            {
                m_load = Box::AssetLoad::Header;

                return;
            }

            m_load = Box::AssetLoad::Full;
        }

        void Image::refreshPlaybackRate()
        {
            const String value = parseText(getAttribute(PLAYBACK_RATE_ATTRIBUTE_NAME)).trim();

            if (value.isEmpty())
            {
                playbackRate = 1.0f;

                return;
            }

            playbackRate = static_cast<float>(std::strtod(value.toChar(), nullptr));
        }

        void Image::bindFrame()
        {
            if (m_previewImage)
            {
                style.background.image.set(m_previewId);
                style.background.image.setRaw(m_previewId);

                return;
            }

            if (!m_texture)
            {
                style.background.image.set(String::sEmpty());
                style.background.image.setRaw("");

                return;
            }

            const String frame = m_texture->getFrameId(m_frame);

            style.background.image.set(frame);
            style.background.image.setRaw(frame);
        }

        void Image::advanceFrame(float inDeltaTime)
        {
            if (m_previewImage || !m_texture || m_texture->getFrameCount() <= 1 || playbackRate == 0.0f)
            {
                return;
            }

            m_elapsed += inDeltaTime;

            const std::size_t count      = m_texture->getFrameCount();
            const bool        bIsReverse = playbackRate < 0.0f;
            const float       rate       = std::abs(playbackRate);

            for (std::size_t step = 0; step < count; step++)
            {
                const int   frameDelay = m_texture->getDelay(m_frame);
                const float delay =
                    std::max(static_cast<float>(frameDelay > 0 ? frameDelay : 100) / rate, GIF_MIN_FRAME_MS);

                if (m_elapsed < delay)
                {
                    break;
                }

                m_elapsed -= delay;
                m_frame = bIsReverse ? (m_frame + count - 1) % count : (m_frame + 1) % count;
            }
        }
    }
}
