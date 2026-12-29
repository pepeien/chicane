#pragma once

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/Container.hpp"
#include "Chicane/Grid/Component/Input/Flags.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_GRID_TYPE(
            Template = "Assets/Engine/UI/Components/Button/Check/Index.grid",
            Style    = "Assets/Engine/UI/Components/Button/Check/Index.decal",
            Alias    = (Button::Check)
        )
        class CHICANE_GRID ButtonCheck : public Container
        {
        public:
            // Tag
            static constexpr inline const char* TAG_ID = "Button::Check";

            // Attributes
            static constexpr inline const char* CHECKED_ATTRIBUTE_NAME  = "checked";
            static constexpr inline const char* ON_INPUT_ATTRIBUTE_NAME = "onInput";

            // Values
            static constexpr inline const char* STATE_CHECKED = "checked";
            static constexpr inline const char* STATE_IDLE    = "idle";

        public:
            CH_CONSTRUCTOR()
            ButtonCheck(const XmlNode& inNode);

        public:
            bool onEvent(const WindowEvent& inEvent) override;

        protected:
            void onTick(float inDeltaTime) override;
            void onClick() override;

        public:
            CH_FUNCTION()
            void toggle();

            CH_FUNCTION()
            void check();

            CH_FUNCTION()
            void uncheck();

        private:
            bool parseChecked(const String& inValue, bool bInFallback) const;
            void setChecked(bool bInIsChecked);
            void refreshChecked();
            void refreshState();
            void commit();
            void emitInput();

        public:
            CH_FIELD()
            bool bIsChecked;

            CH_FIELD()
            String checkState;

        private:
            // Flags
            InputFlags m_flags;
        };
    }
}
