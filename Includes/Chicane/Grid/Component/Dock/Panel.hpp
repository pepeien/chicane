#pragma once

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component.hpp"
#include "Chicane/Grid/Component/Container.hpp"
#include "Chicane/Grid/Component/Dock/Handle.hpp"
#include "Chicane/Grid/Component/Dock/Panel/Flags.hpp"
#include "Chicane/Grid/Component/Dock/Panel/State.hpp"
#include "Chicane/Grid/Component/Dock/Side.hpp"

namespace Chicane
{
    namespace Grid
    {
        class Dock;
        struct DockRegion;

        CH_TYPE(Manual)
        class CHICANE_GRID DockPanel : public Container
        {
            friend class Dock;

        public:
            // Tag
            static constexpr inline const char* TAG_ID = "DockPanel";

            // Properties
            static constexpr inline const char* SIDE_ATTRIBUTE_NAME         = "side";
            static constexpr inline const char* SIZE_ATTRIBUTE_NAME         = "size";
            static constexpr inline const char* MIN_SIZE_ATTRIBUTE_NAME     = "min-size";
            static constexpr inline const char* MAX_SIZE_ATTRIBUTE_NAME     = "max-size";
            static constexpr inline const char* IS_RESIZABLE_ATTRIBUTE_NAME = "isResizable";
            static constexpr inline const char* IS_GRABBABLE_ATTRIBUTE_NAME = "isGrabbable";
            static constexpr inline const char* HANDLE_ATTRIBUTE_NAME       = "handle";
            static constexpr inline const char* SIDE_TYPE_FILL              = "fill";
            static constexpr inline const char* SIDE_TYPE_CENTER            = "center";
            static constexpr inline const char* SIDE_TYPE_FLOAT             = "float";
            static constexpr inline const char* SIDE_TYPE_LEFT              = "left";
            static constexpr inline const char* SIDE_TYPE_RIGHT             = "right";
            static constexpr inline const char* SIDE_TYPE_TOP               = "top";
            static constexpr inline const char* SIDE_TYPE_BOTTOM            = "bottom";
            static constexpr inline const char* DEFAULT_SIZE                = "25%";
            static constexpr inline const char* DEFAULT_MIN_SIZE            = "4em";
            static constexpr inline const char* ORIENTATION_LANDSCAPE       = "landscape";
            static constexpr inline const char* ORIENTATION_PORTRAIT        = "portrait";

        public:
            static DockPanel* sFindFrom(Component* inComponent);

        public:
            CH_CONSTRUCTOR()
            DockPanel(const XmlNode& inNode);
            ~DockPanel() override;

        protected:
            // Lifecycle
            void onRefresh() override;

            // Layout
            void refreshSize() override;
            void refreshPosition() override;

        public:
            // Status
            bool isFill() const;
            bool isFloating() const;
            bool isResizable() const;
            bool isGrabbable() const;
            bool hasAssignedHandle() const;
            bool isAssignedHandle(const Component* inComponent) const;
            bool hasExtent() const;
            DockPanelFlags getFlags() const;

            // Side
            DockSide getSide() const;
            void setSide(DockSide inSide);

            // Settings
            void setGrabbable(bool bInIsGrabbable);

            // Handle
            const String& getHandleId() const;
            Component* findAssignedHandle() const;
            DockHandle* getHandle() const;

            // Size
            const String& getSizeValue() const;
            const String& getMinSizeValue() const;
            const String& getMaxSizeValue() const;
            float getExtent() const;
            void setExtent(float inValue);
            void clearExtent();

            // Float
            const Vec2& getFloatPosition() const;
            void setFloatPosition(const Vec2& inValue);
            const Vec2& getFloatSize() const;
            void setFloatSize(const Vec2& inValue);

        protected:
            // Hierarchy
            void refreshPeripherals();

        private:
            // Status
            bool hasFlags(DockPanelFlags inFlag) const;
            void setFlags(DockPanelFlags inFlag, bool bInIsEnabled);

            // Properties
            bool parseFlag(const String& inValue, bool bInFallback) const;
            void refreshAttributes();
            void refreshHandle();
            void refreshOrientation();
            const DockRegion* region() const;
            DockSide parseSide(const String& inValue) const;
            String toSideString(DockSide inSide) const;

        public:
            // Properties
            CH_FIELD()
            String orientation;

        private:
            // State
            DockPanelState m_panel;
        };
    }
}
