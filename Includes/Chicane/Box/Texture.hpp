// .btex
// <Asset version="2" id="Gray" vendor="PNG" width="1" height="1">
//     <Value>base64</Value>
// </Asset>

#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset.hpp"

#include "Chicane/Core/Image.hpp"
#include "Chicane/Core/Image/Vendor.hpp"

#include <cstdint>
#include <memory>
#include <vector>

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX Texture : public Asset
        {
        public:
            // File
            static constexpr inline const char*         EXTENSION = ".btex";

            // Tag
            static constexpr inline const char*         TAG = "Texture";

            // Attributes
            static constexpr inline const char*         VENDOR_ATTRIBUTE_NAME = "vendor";
            static constexpr inline const char*         WIDTH_ATTRIBUTE_NAME  = "width";
            static constexpr inline const char*         HEIGHT_ATTRIBUTE_NAME = "height";
            static constexpr inline const char*         MIPS_ATTRIBUTE_NAME   = "mips";
            static constexpr inline const char*         NORMAL_ATTRIBUTE_NAME = "normal";
            static constexpr inline const char*         MIPS_TAG              = "Mips";
            static constexpr inline const char*         MIP_TAG               = "Mip";
            static constexpr inline const char*         LEVEL_ATTRIBUTE_NAME  = "level";

            // Values
            static constexpr inline const std::uint32_t FORMAT_VERSION    = 2;
            static constexpr inline const char*         DEFAULT_SOURCE    = "Assets/Engine/Textures/Checkered.btex";
            static constexpr inline const char*         DEFAULT_REFERENCE = "Checkered";
            static constexpr inline const char*         GRAY_SOURCE       = "Assets/Engine/Textures/Color/Gray.btex";
            static constexpr inline const char*         GRAY_REFERENCE    = "Color_Gray";

        public:
            static const Texture* sGetDefault();

        public:
            Texture(const FileSystem::Path& inFilepath);

            virtual ~Texture() = default;

        public:
            bool isEmpty() const;
            bool isAnimated() const;
            bool isNormal() const;
            bool bakeMips();
            ImageVendor getVendor() const;
            void setVendor(const String& inValue);
            void setVendor(ImageVendor inValue);
            Image::Reference getData() const;
            void setData(const FileSystem::Path& inFilepath);
            void setData(const Image::Raw& inData);
            void setNormal(bool bInIsNormal);
            std::shared_ptr<ImageMipChain> getMipChain(std::size_t inIndex = 0) const;
            std::size_t getFrameCount() const;
            int getDelay(std::size_t inIndex) const;
            Image::Reference getFrame(std::size_t inIndex) const;
            String getFrameId(std::size_t inIndex) const;

        private:
            bool fetchMipsFromXML();
            bool looksLikeNormal() const;
            void fetchVendorFromXML();
            void fetchDataFromXML();
            void rebuildFrames();
            void rebuildMipChains();
            void bakePreview();
            void writeMipsToXML(const ImageMipChain& inChain);

        private:
            bool                                        m_bIsNormal;
            ImageVendor                                 m_vendor;
            Image::Instance                             m_data;
            std::vector<Image::Instance>                m_frames;
            std::vector<int>                            m_delays;
            std::vector<std::shared_ptr<ImageMipChain>> m_chains;
        };
    }
}