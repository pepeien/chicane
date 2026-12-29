#pragma once

#include <cstddef>
#include <vector>

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/Container.hpp"
#include "Chicane/Grid/Component/Input/Flags.hpp"
#include "Chicane/Grid/Component/Input/Select/Option.hpp"

namespace Chicane
{
    namespace Grid
    {

        CH_GRID_TYPE(
            Template = "Assets/Engine/UI/Components/Input/Select/Index.grid",
            Style    = "Assets/Engine/UI/Components/Input/Select/Index.decal",
            Alias    = (Input::Select)
        )
        class CHICANE_GRID InputSelect : public Container
        {
        public:
            // Tag
            static constexpr inline const char* TAG_ID = "Input::Select";

            // Properties
            static constexpr inline const char* VALUE_ATTRIBUTE_NAME       = "value";
            static constexpr inline const char* PLACEHOLDER_ATTRIBUTE_NAME = "placeholder";
            static constexpr inline const char* ON_INPUT_ATTRIBUTE_NAME    = "onInput";

        public:
            CH_CONSTRUCTOR()
            InputSelect(const XmlNode& inNode);

        public:
            bool onEvent(const WindowEvent& inEvent) override;
            void tick(float inDeltaTime) override;

        protected:
            void onTick(float inDeltaTime) override;
            void onRefresh() override;
            void onFocus() override;
            void onBlur() override;

        public:
            bool isHighlighted(const InputSelectOption* inOption) const;

            CH_FUNCTION()
            void toggle();

            CH_FUNCTION()
            void open();

            CH_FUNCTION()
            void close();

            CH_FUNCTION()
            void choose(String inValue);

            std::vector<InputSelectOption*> getOptions() const;
            std::vector<InputSelectOption*> getVisibleOptions() const;
            void pick(InputSelectOption* inOption);

        private:
            void refreshValue();
            void refreshItems();
            void refreshLabel();
            void refreshHighlight();
            void commit();
            void emitInput();
            void moveHighlight(int inDelta);
            void chooseHighlighted();

        public:
            CH_FIELD()
            bool bIsOpen;

            CH_FIELD()
            String value;

            CH_FIELD()
            String label;

            CH_FIELD()
            String placeholder;

            CH_FIELD()
            std::vector<String> items;

        private:
            // Flags
            InputFlags  m_flags;

            // Highlight
            std::size_t m_highlighted;
        };
    }
}
