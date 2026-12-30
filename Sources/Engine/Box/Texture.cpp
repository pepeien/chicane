#include "Chicane/Box/Texture.hpp"

#include <algorithm>

#include "Chicane/Box/Asset/Preview.hpp"

#include "Chicane/Core/Base64.hpp"
#include "Chicane/Core/Xml.hpp"

namespace Chicane
{
    namespace Box
    {
        const Texture* Texture::sGetDefault()
        {
            return nullptr;
        }

        Texture::Texture(const FileSystem::Path& inFilepath)
            : Asset(inFilepath),
              m_flags(TextureFlags::None),
              m_vendor(ImageVendor::Undefined),
              m_data(std::make_shared<Image>()),
              m_frames()
        {
            fetchVendorFromXML();
            fetchDataFromXML();
        }

        bool Texture::isEmpty() const
        {
            if (m_data && m_data->getPixels() != nullptr && m_data->getWidth() > 0 && m_data->getHeight() > 0)
            {
                return false;
            }

            const std::shared_ptr<ImageMipChain> chain = getMipChain(0);

            return !chain || chain->isEmpty();
        }

        bool Texture::isAnimated() const
        {
            return getFrameCount() > 1;
        }

        ImageVendor Texture::getVendor() const
        {
            return m_vendor;
        }

        void Texture::setVendor(const String& inValue)
        {
            setVendor(Image::sParseVendor(inValue));
        }

        void Texture::setVendor(ImageVendor inValue)
        {
            m_vendor = inValue;

            setAttribute(VENDOR_ATTRIBUTE_NAME, Image::sGetVendorExtension(m_vendor));
        }

        Image::Reference Texture::getData() const
        {
            return m_data;
        }

        void Texture::setData(const FileSystem::Path& inFilepath)
        {
            if (!FileSystem::exists(inFilepath))
            {
                throw std::runtime_error("Texture source file was not found");
            }

            setVendor(inFilepath.extension().toString());
            setData(FileSystem::readUnsigned(inFilepath));
        }

        void Texture::setData(const Image::Raw& inData)
        {
            if (!setPayload(Base64::encode(inData)))
            {
                throw std::runtime_error("Failed to save the texture [" + m_header.filepath.toString() + "] data");
            }

            m_data.reset(new Image(inData, m_vendor));
            rebuildFrames();
            bakePreview();

            if (m_vendor != ImageVendor::Hdr && !(m_data && m_data->isHdr()))
            {
                bakeMips();
            }
        }

        bool Texture::isNormal() const
        {
            return hasFlags(TextureFlags::Normal);
        }

        TextureFlags Texture::getFlags() const
        {
            return m_flags;
        }

        bool Texture::hasFlags(TextureFlags inFlag) const
        {
            return has(m_flags, inFlag);
        }

        void Texture::setFlags(TextureFlags inFlag, bool bInIsEnabled)
        {
            if (bInIsEnabled)
            {
                m_flags |= inFlag;

                return;
            }

            m_flags &= ~inFlag;
        }

        void Texture::setNormal(bool bInIsNormal)
        {
            setFlags(TextureFlags::Normal, bInIsNormal);
            setAttribute(NORMAL_ATTRIBUTE_NAME, bInIsNormal ? "true" : "false");
        }

        std::shared_ptr<ImageMipChain> Texture::getMipChain(std::size_t inIndex) const
        {
            if (m_frames.chains.empty())
            {
                return {};
            }

            return m_frames.chains.at(std::min(inIndex, m_frames.chains.size() - 1));
        }

        bool Texture::bakeMips()
        {
            if (m_vendor == ImageVendor::Hdr || (m_data && m_data->isHdr()))
            {
                return false;
            }

            if (isAnimated())
            {
                if (m_frames.chains.empty())
                {
                    rebuildMipChains();
                }

                return false;
            }

            Image::Instance source;

            if (!m_frames.chains.empty() && m_frames.chains.front())
            {
                source = m_frames.chains.front()->decode(0);
            }

            if (!source)
            {
                source = m_data;
            }

            if (!source || source->getPixels() == nullptr || source->getWidth() <= 0 || source->getHeight() <= 0)
            {
                return false;
            }

            std::shared_ptr<ImageMipChain> chain = std::make_shared<ImageMipChain>(
                Image::sMakeMipChain(*source, Image::MAX_SIZE, isNormal() || looksLikeNormal())
            );

            if (chain->isEmpty())
            {
                return false;
            }

            chain->ensureDecoded(chain->streamTailMinMip());

            m_frames.chains = {chain};

            writeMipsToXML(*chain);
            setVersion(FORMAT_VERSION);

            return true;
        }

        std::size_t Texture::getFrameCount() const
        {
            return m_frames.images.empty() ? 1 : m_frames.images.size();
        }

        int Texture::getDelay(std::size_t inIndex) const
        {
            if (m_frames.delays.empty())
            {
                return 0;
            }

            const int delay = m_frames.delays.at(std::min(inIndex, m_frames.delays.size() - 1));

            return delay < 20 ? 100 : delay;
        }

        Image::Reference Texture::getFrame(std::size_t inIndex) const
        {
            if (m_frames.images.empty())
            {
                return m_data;
            }

            return m_frames.images.at(std::min(inIndex, m_frames.images.size() - 1));
        }

        String Texture::getFrameId(std::size_t inIndex) const
        {
            if (inIndex == 0)
            {
                return getId();
            }

            String result = getId();

            result.append(":");
            result.append(String(std::to_string(inIndex)));

            return result;
        }

        void Texture::fetchVendorFromXML()
        {
            if (isXMLEmpty())
            {
                return;
            }

            m_vendor = Image::sParseVendor(getAttribute(VENDOR_ATTRIBUTE_NAME));

            setFlags(
                TextureFlags::Normal,
                String(getAttribute(NORMAL_ATTRIBUTE_NAME)).toLower().equals("true") || looksLikeNormal()
            );
        }

        void Texture::fetchDataFromXML()
        {
            if (isXMLEmpty())
            {
                return;
            }

            if (m_vendor != ImageVendor::Hdr && fetchMipsFromXML())
            {
                rebuildFrames();

                return;
            }

            const String payload = getPayload();

            if (!payload.isEmpty())
            {
                m_data.reset(new Image(Base64::decodeToUnsigned(payload), m_vendor));
                rebuildFrames();
                rebuildMipChains();

                return;
            }

            if (fetchMipsFromXML())
            {
                rebuildFrames();
            }
        }

        void Texture::rebuildFrames()
        {
            m_frames.images.clear();
            m_frames.delays.clear();

            if (!m_data)
            {
                return;
            }

            const int count = m_data->getFrameCount();

            if (count <= 1)
            {
                m_frames.images.push_back(m_data);
                m_frames.delays.push_back(m_data->getDelay(0));

                return;
            }

            for (int i = 0; i < count; i++)
            {
                m_frames.images.push_back(
                    std::make_shared<Image>(
                        m_data->getPixels(i),
                        m_data->getWidth(),
                        m_data->getHeight(),
                        m_data->getChannel(),
                        m_data->getFormat()
                    )
                );
                m_frames.delays.push_back(m_data->getDelay(i));
            }

            m_data = m_frames.images.front();
        }

        void Texture::rebuildMipChains()
        {
            m_frames.chains.clear();

            const bool bIsNormal = isNormal() || looksLikeNormal();

            if (m_frames.images.empty() && m_data)
            {
                m_frames.chains.push_back(
                    std::make_shared<ImageMipChain>(Image::sMakeMipChain(*m_data, Image::MAX_SIZE, bIsNormal))
                );
                m_frames.chains.back()->ensureDecoded(m_frames.chains.back()->streamTailMinMip());

                return;
            }

            for (const Image::Instance& frame : m_frames.images)
            {
                if (!frame)
                {
                    m_frames.chains.push_back({});

                    continue;
                }

                std::shared_ptr<ImageMipChain> chain =
                    std::make_shared<ImageMipChain>(Image::sMakeMipChain(*frame, Image::MAX_SIZE, bIsNormal));

                chain->ensureDecoded(chain->streamTailMinMip());
                m_frames.chains.push_back(std::move(chain));
            }
        }

        void Texture::bakePreview()
        {
            if (isEmpty() || getFilepath().isEmpty() || !m_data)
            {
                return;
            }

            AssetPreview::sWrite(getXML(), AssetType::Texture, *m_data);
        }

        void Texture::writeMipsToXML(const ImageMipChain& inChain)
        {
            XmlNode root = getXML();

            if (root.empty() || inChain.isEmpty())
            {
                return;
            }

            setAttribute(WIDTH_ATTRIBUTE_NAME, String(std::to_string(inChain.getWidth())));
            setAttribute(HEIGHT_ATTRIBUTE_NAME, String(std::to_string(inChain.getHeight())));
            setAttribute(MIPS_ATTRIBUTE_NAME, String(std::to_string(inChain.getCount())));

            if (isNormal() || looksLikeNormal())
            {
                setNormal(true);
            }

            XmlNode value = root.getChild(VALUE_TAG);

            if (!value.empty())
            {
                root.removeChild(value);
            }

            XmlNode mips = root.getChild(MIPS_TAG);

            if (!mips.empty())
            {
                root.removeChild(mips);
            }

            mips = root.appendChild(MIPS_TAG);

            for (std::uint32_t level = 0; level < inChain.getCount(); level++)
            {
                const ImageMip& mip = inChain.levels[level];

                if (mip.encoded.empty())
                {
                    continue;
                }

                XmlNode node = mips.appendChild(MIP_TAG);

                node.setAttribute(LEVEL_ATTRIBUTE_NAME, String(std::to_string(level)));
                node.setText(Base64::encode(mip.encoded));
            }
        }

        bool Texture::fetchMipsFromXML()
        {
            XmlNode root = getXML();

            if (root.empty())
            {
                return false;
            }

            XmlNode mips = root.getChild(MIPS_TAG);

            if (mips.empty())
            {
                return false;
            }

            std::shared_ptr<ImageMipChain> chain = std::make_shared<ImageMipChain>();
            chain->bIsNormal                     = isNormal() || looksLikeNormal();

            std::uint32_t width  = getUint(WIDTH_ATTRIBUTE_NAME, 0);
            std::uint32_t height = getUint(HEIGHT_ATTRIBUTE_NAME, 0);
            std::uint32_t count  = getUint(MIPS_ATTRIBUTE_NAME, 0);

            for (XmlNode node = mips.getChild(MIP_TAG); node; node = node.getNextSibling(MIP_TAG))
            {
                const std::uint32_t level = node.parseUint(LEVEL_ATTRIBUTE_NAME, 0);

                if (chain->levels.size() <= level)
                {
                    chain->levels.resize(level + 1);
                }

                ImageMip& mip = chain->levels[level];
                mip.encoded   = Base64::decodeToUnsigned(node.getText());
            }

            if (chain->levels.empty())
            {
                return false;
            }

            if (count == 0)
            {
                count = static_cast<std::uint32_t>(chain->levels.size());
            }

            if (width == 0 || height == 0)
            {
                for (std::uint32_t level = 0; level < chain->levels.size(); level++)
                {
                    if (chain->levels[level].encoded.empty())
                    {
                        continue;
                    }

                    const Image::Instance decoded = chain->decode(level);

                    if (!decoded)
                    {
                        continue;
                    }

                    width  = Image::sMipDimension(static_cast<std::uint32_t>(decoded->getWidth()), 0) << level;
                    height = Image::sMipDimension(static_cast<std::uint32_t>(decoded->getHeight()), 0) << level;

                    break;
                }
            }

            if (chain->levels.size() < count)
            {
                chain->levels.resize(count);
            }

            for (std::uint32_t level = 0; level < chain->levels.size(); level++)
            {
                ImageMip& mip = chain->levels[level];
                mip.width     = static_cast<int>(Image::sMipDimension(width, level));
                mip.height    = static_cast<int>(Image::sMipDimension(height, level));
            }

            chain->ensureDecoded(chain->streamTailMinMip());

            m_frames.chains = {chain};

            {
                Image::Instance tail = chain->decode(chain->streamTailMinMip());

                Image::Instance top = chain->decode(0);

                const bool bHasTail = static_cast<bool>(tail);

                if (bHasTail)
                {
                    m_data = tail;
                }

                const bool bHasTop = !bHasTail && (top);

                if (bHasTop)
                {
                    m_data = top;
                }
            }

            return !chain->isEmpty();
        }

        bool Texture::looksLikeNormal() const
        {
            const String id   = getId().toLower();
            const String path = getFilepath().toString().toLower();

            return id.contains("normal") || id.contains("bump") || path.contains("normal") || path.contains("bump");
        }
    }
}
