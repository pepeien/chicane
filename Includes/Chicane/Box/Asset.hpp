#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset/Header.hpp"
#include "Chicane/Box/Asset/Type.hpp"

#include "Chicane/Core/Serializable.hpp"
#include "Chicane/Core/Xml.hpp"

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX Asset : public Serializable
        {
        public:
            // Tag
            static constexpr inline const char*         TAG       = "Asset";
            static constexpr inline const char*         VALUE_TAG = "Value";

            // Attributes
            static constexpr inline const char*         VERSION_ATTRIBUTE_NAME = "version";
            static constexpr inline const char*         ID_ATTRIBUTE_NAME      = "id";

            // Values
            static constexpr inline const std::uint32_t CURRENT_VERSION = 1;

        public:
            Asset(const FileSystem::Path& inFilepath);

            virtual ~Asset() = default;

        public:
            // Status
            bool isType(AssetType inType) const;
            bool isXMLEmpty() const;

            // Header
            const AssetHeader& getHeader() const;
            void setHeader(const AssetHeader& inHeader);
            const FileSystem::Path& getFilepath() const;
            void setFilepath(const FileSystem::Path& inFilepath);
            std::uint32_t getVersion() const;
            void setVersion(std::uint32_t inVersion);
            const String& getId() const;
            void setId(const String& inId);
            AssetType getType() const;
            void setType(AssetType inType);

            // Payload
            bool setPayload(const String& inData);
            XmlNode getXML() const;
            String getPayload() const;
            void saveXML();

        protected:
            // Attributes
            String getXmlAttribute(const String& inId) const;
            void setXmlAttribute(const String& inId, const String& inData);

        private:
            // XML
            void createXML(const FileSystem::Path& inFilepath);
            void fetchXML(const FileSystem::Path& inFilepath);

        protected:
            // Header
            AssetHeader m_header;
        };
    }
}
