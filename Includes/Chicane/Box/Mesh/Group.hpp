#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset/Reference.hpp"

#include "Chicane/Core/Math/Mat/Mat4.hpp"
#include "Chicane/Core/Math/Transform.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Xml.hpp"

namespace Chicane
{
    namespace Box
    {
        struct CHICANE_BOX MeshGroup
        {
        public:
            // Tag
            static constexpr inline const char* TAG = "Group";

            // Attributes
            static constexpr inline const char* ID_ATTRIBUTE_NAME                = "id";
            static constexpr inline const char* BONE_ATTRIBUTE_NAME              = "bone";
            static constexpr inline const char* TRANSLATION_ATTRIBUTE_NAME       = "translation";
            static constexpr inline const char* ROTATION_ATTRIBUTE_NAME          = "rotation";
            static constexpr inline const char* SCALE_ATTRIBUTE_NAME             = "scale";
            static constexpr inline const char* EMISSIVE_STRENGTH_ATTRIBUTE_NAME = "emissiveStrength";
            static constexpr inline const char* TILE_SIZE_ATTRIBUTE_NAME         = "tileSize";

        public:
            bool isValid() const;
            bool hasMaterial() const;
            const String& getId() const;
            void setId(const String& inId);
            const String& getBone() const;
            void setBone(const String& inBone);

            const AssetReference& getModel() const;
            void setModel(const XmlNode& inNode, const FileSystem::Path& inBase = {});

            void setModel(const String& inSource, const String& inReference);
            const AssetReference& getMaterial() const;

            void setMaterial(const AssetReference& inValue);
            void setMaterial(const XmlNode& inNode, const FileSystem::Path& inBase = {});

            void setMaterial(const String& inSource, const String& inReference);
            void saveMaterial(XmlNode& outNode) const;
            const Transform& getTransform() const;
            const Mat4& getModelMatrix() const;
            void setTransform(const Transform& inTransform);
            void setTransform(const XmlNode& inNode);
            void saveTransform(XmlNode& outNode) const;
            float getEmissiveStrength() const;
            void setEmissiveStrength(float inValue);
            float getTileSize() const;
            void setTileSize(float inValue);

        private:
            // Identity
            String         m_id   = "";
            String         m_bone = "";

            // Asset
            AssetReference m_model    = {};
            AssetReference m_material = {};

            // Transform
            Transform      m_transform = {};

            // Material
            float          m_emissiveStrength = 1.0f;
            float          m_tileSize         = 0.0f;
        };
    }
}
