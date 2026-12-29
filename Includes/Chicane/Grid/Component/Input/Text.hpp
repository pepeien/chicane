#pragma once

#include "Chicane/Core/Math/Vec/Vec2.hpp"
#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/Input/Text/Flags.hpp"
#include "Chicane/Grid/Component/Text.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_GRID_TYPE(
            Template = "Assets/Engine/UI/Components/Input/Text/Index.grid",
            Style    = "Assets/Engine/UI/Components/Input/Text/Index.decal",
            Alias    = (Input::Text)
        )
        class CHICANE_GRID InputText : public Text
        {
        public:
            // Tag
            static constexpr inline const char* TAG_ID = "Input::Text";

            // Attributes
            static constexpr inline const char* VALUE_ATTRIBUTE_NAME    = "value";
            static constexpr inline const char* ON_INPUT_ATTRIBUTE_NAME = "onInput";

        public:
            CH_CONSTRUCTOR()
            InputText(const XmlNode& inNode);

        public:
            bool onEvent(const WindowEvent& inEvent) override;

        protected:
            void onRefresh() override;
            void onLoad() override;
            void onFocus() override;
            void onBlur() override;
            void refreshSize() override;
            void refreshPosition() override;

        private:
            bool hasSelection() const;
            bool moveCaret(int inDelta, bool bInShouldSelect);
            bool beginSelect(const Vec2& inLocation, bool bInShouldExtend);
            bool updateSelect(const Vec2& inLocation);
            void refreshValue();
            void refreshChrome();
            void hoistChrome();
            void insert(const String& inText);
            void erase();
            void eraseForward();
            void commit();
            void emitInput();
            void setTextInputActive(bool bInIsActive);
            void setCaret(std::size_t inIndex, bool bInShouldSelect);
            std::size_t codepointCount() const;
            Vec2 toContentPoint(const Vec2& inLocation) const;
            std::size_t hitIndex(const Vec2& inLocation) const;
            void selectAll();
            void collapseSelection();
            void deleteSelection();

        public:
            CH_FIELD()
            String value;

            CH_FIELD()
            Vec2 caret;

            CH_FIELD()
            Vec2 selection;

            CH_FIELD()
            float selectionWidth;

            CH_FIELD()
            String caretColor;

        private:
            // Flags
            InputTextFlags m_flags;

            // Edit
            String         m_pendingText;
            std::size_t    m_caret;
            std::size_t    m_anchor;
        };
    }
}
