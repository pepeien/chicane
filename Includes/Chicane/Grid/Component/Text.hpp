#pragma once

#include "Chicane/Box/Font.hpp"

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/Scrollable.hpp"
#include "Chicane/Grid/Component/Text/Glyph.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_TYPE(Manual)
        class CHICANE_GRID Text : public Scrollable
        {
        public:
            // Tag
            static constexpr inline const char* TAG_ID = "Text";

        public:
            CH_CONSTRUCTOR()
            Text(const XmlNode& inNode);
            ~Text() override;

        public:
            void refresh() override;
            bool isHitTarget() const override;
            Vec2 getTransformPivot() const override;

        protected:
            void onRefresh() override;
            void refreshSize() override;
            void refreshPosition() override;

        public:
            CH_FUNCTION()
            const String& getText() const;

            CH_FUNCTION()
            void setText(const String& inValue);

            const Vec2& getContentSize() const;
            std::size_t getGlyphCount() const;
            float getInsertionX(std::size_t inIndex) const;
            std::size_t getInsertionIndexAt(float inLocalX) const;

        protected:
            void refreshPeripherals();

        private:
            bool hasFont() const;
            bool getGlyphVisualBounds(Vec2& outMin, Vec2& outMax) const;
            void refreshFont();
            void refreshText();
            void applyContentSize();
            void applyTextAlignment(std::size_t inStart, std::size_t inEnd, float inLineWidth);
            void syncGlyphs();
            TextGlyph* acquireGlyph(std::size_t inIndex);

        private:
            String                    m_text;
            String                    m_parsedText;
            String                    m_layoutSignature;
            const Chicane::Box::Font* m_font;
            Vec2                      m_contentSize;
            std::vector<TextGlyph*>   m_glyphs;
        };
    }
}