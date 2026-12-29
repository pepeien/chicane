#pragma once

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Window/Event.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/Container.hpp"
#include "Chicane/Grid/Component/Window/Flags.hpp"
#include "Chicane/Grid/Component/Window/Move.hpp"
#include "Chicane/Grid/Component/Window/Resize.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_GRID_TYPE(
            Template = "Assets/Engine/UI/Components/Window/Index.grid",
            Style    = "Assets/Engine/UI/Components/Window/Index.decal",
            Alias    = (Window)
        )
        class CHICANE_GRID Window : public Container
        {
        public:
            // Tag
            static constexpr inline const char* TAG_ID = "Window";

            // Attributes
            static constexpr inline const char* IS_OPEN_ATTRIBUTE_NAME      = "isOpen";
            static constexpr inline const char* TITLE_ATTRIBUTE_NAME        = "title";
            static constexpr inline const char* HANDLE_ATTRIBUTE_NAME       = "handle";
            static constexpr inline const char* IS_GRABBABLE_ATTRIBUTE_NAME = "isGrabbable";
            static constexpr inline const char* IS_RESIZABLE_ATTRIBUTE_NAME = "isResizable";
            static constexpr inline const char* ON_CLOSE_ATTRIBUTE_NAME     = "onClose";

            // Value
            static constexpr inline const char* BAR_CLASS_NAME = "window__bar";

        public:
            static Window* sFindFrom(Component* inComponent);

        public:
            CH_CONSTRUCTOR()
            Window(const XmlNode& inNode);

        public:
            // Event
            bool onEvent(const WindowEvent& inEvent) override;

            // Lifecycle
            void tick(float inDeltaTime) override;

        protected:
            // Layout
            void refreshSize() override;
            void refreshPosition() override;

        public:
            // Status
            bool isGrabbable() const;
            bool isResizable() const;
            bool hasAssignedHandle() const;
            bool isAssignedHandle(const Component* inComponent) const;
            WindowFlags getFlags() const;

            // Lifecycle
            CH_FUNCTION()
            void dismiss();

            // Settings
            void setGrabbable(bool bInIsGrabbable);
            void setResizable(bool bInIsResizable);
            Component* findAssignedHandle() const;

        private:
            // Status
            bool hasFlags(WindowFlags inFlag) const;
            void setFlags(WindowFlags inFlag, bool bInIsEnabled);

            // Handle
            bool canMoveFrom(Component* inHit) const;

            // Lifecycle
            void refreshOpenState();
            void refreshTitleVisibility();

            // Move
            void beginMove(const Vec2& inLocation);
            void updateMove(const Vec2& inLocation);
            void endMove();
            void shift(const Vec2& inDelta);

            // Resize
            std::uint8_t hitResize(const Vec2& inLocation) const;
            void beginResize(std::uint8_t inEdge, const Vec2& inLocation);
            void updateResize(const Vec2& inLocation);
            void endResize();
            void applyExtent(float inWidth, float inHeight);
            void applyResizeCursor(std::uint8_t inEdge);
            void refreshResizeCursor(const Vec2& inLocation);
            void clearCursor();
            float resizeGrip() const;

        public:
            // Flags
            CH_FIELD()
            bool bIsVisible;

            CH_FIELD()
            bool bHasTitle;

            // Properties
            CH_FIELD()
            String title;

        private:
            // Flags
            WindowFlags  m_flags;

            // Handle
            String       m_handleId;

            // Move
            WindowMove   m_move;

            // Resize
            WindowResize m_resize;
        };
    }
}
