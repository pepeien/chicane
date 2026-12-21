#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Font/Family/Glyphs.hpp"
#include "Chicane/Box/Font/Glyph.hpp"

#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Box
    {
        struct CHICANE_BOX FontFamily
        {
        public:
            static inline const FontFamily& sEmpty()
            {
                static const FontFamily result;

                return result;
            }

        private:
            static std::uint64_t sKerningKey(char32_t inLeft, char32_t inRight);

        public:
            FontFamily();

        public:
            // Status
            bool hasGlyph(char inCharacter) const;
            bool hasGlyph(char32_t inCode) const;
            bool isVariable() const;

            // Name
            const String& getName() const;
            void setName(const String& inValue);
            const String& getFamily() const;
            void setFamily(const String& inValue);

            // Metrics
            float getAscender() const;
            float getDescender() const;
            float getLineHeight() const;
            void setMetrics(float inAscender, float inDescender);

            // Kerning
            float getKerning(char32_t inLeft, char32_t inRight) const;
            void addKerning(char32_t inLeft, char32_t inRight, float inValue);

            // Weight
            float getWeight() const;
            void setWeight(float inValue);
            float getWeightMin() const;
            float getWeightMax() const;
            void setWeightRange(float inMinimum, float inMaximum);

            // Glyph
            const FontFamilyGlyphs& getGlyphs() const;
            const FontGlyph& getGlyph(char inCharacter) const;
            const FontGlyph& getGlyph(char32_t inCode) const;
            void addGlyph(const FontFamilyGlyphs& inValue);
            void addGlyph(const FontGlyph& inValue);

        private:
            // Name
            String             m_name;
            String             m_family;

            // Glyph
            FontFamilyGlyphs   m_glyphs;

            // Metrics
            float              m_ascender  = 0.0f;
            float              m_descender = 0.0f;

            // Weight
            float              m_weight    = 400.0f;
            float              m_weightMin = 400.0f;
            float              m_weightMax = 400.0f;

            // Kerning
            FontFamilyKernings m_kernings;
        };
    }
}
