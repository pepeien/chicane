// .bmdl
// <Asset version="1" id="Cube" vendor="OBJ">
//     <Value>base64</Value>
// </Asset>

#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset.hpp"
#include "Chicane/Box/Model/Parsed.hpp"
#include "Chicane/Box/Model/Parsed/Map.hpp"
#include "Chicane/Box/Model/Raw.hpp"
#include "Chicane/Box/Model/Vendor.hpp"

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX Model : public Asset
        {
        public:
            // File
            static constexpr inline const char* EXTENSION = ".bmdl";

            // Tag
            static constexpr inline const char* TAG = "Model";

            // Attribute
            static constexpr inline const char* VENDOR_ATTRIBUTE_NAME = "vendor";

            // Values
            static constexpr inline const char* DEFAULT_SOURCE    = "Assets/Engine/Models/Shape/Cube.bmdl";
            static constexpr inline const char* DEFAULT_REFERENCE = "Body";
            static constexpr inline const char* SPHERE_SOURCE     = "Assets/Engine/Models/Shape/Sphere.bmdl";
            static constexpr inline const char* SPHERE_REFERENCE  = "Sphere_Body";

        public:
            static ModelVendor sParseVendor(const String& inValue);
            static const String& sGetVendorExtension(ModelVendor inValue);
            static const Model* sGetDefault();
            static void sGenerateTangents(ModelParsed& outModel);

        public:
            Model(const FileSystem::Path& inFilepath);

            virtual ~Model() = default;

        public:
            // Vendor
            ModelVendor getVendor() const;
            void setVendor(const String& inValue);
            void setVendor(ModelVendor inValue);

            // Data
            const ModelParsedMap& getData() const;
            void setData(const FileSystem::Path& inFilepath);
            void setData(const ModelRaw& inData);
            void setCooked(const ModelParsedMap& inData);
            const ModelParsed& getModel(const String& inId) const;
            String getUniqueId(const String& inId) const;

        private:
            // Fetch
            void fetchVendorFromXML();
            void fetchDataFromXML();
            void bakePreview();

            // Parse
            ModelParsedMap parseData(const ModelRaw& inValue) const;
            ModelParsedMap normalizeData(const ModelParsedMap& inValue) const;

        private:
            // Vendor
            ModelVendor    m_vendor;

            // Data
            ModelParsedMap m_data;
        };
    }
}
