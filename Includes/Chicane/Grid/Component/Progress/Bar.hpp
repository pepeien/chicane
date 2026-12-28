#pragma once

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Grid.hpp"
#include "Chicane/Grid/Component/Container.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_GRID_TYPE(
            Template = "Assets/Engine/UI/Components/Progress/Bar/Index.grid",
            Style    = "Assets/Engine/UI/Components/Progress/Bar/Index.decal",
            Alias    = (Progress::Bar)
        )
        class CHICANE_GRID ProgressBar : public Container
        {
        public:
            // Tag
            static constexpr inline const char* TAG_ID = "Progress::Bar";

            // Attributes
            static constexpr inline const char* PERCENTAGE_ATTRIBUTE_NAME = "percentage"; // [`0.0`, `100.0`]

        public:
            CH_CONSTRUCTOR()
            ProgressBar(const XmlNode& inNode);

        protected:
            void onTick(float inDeltaTime) override;

        private:
            void refreshPercentage();

        public:
            CH_FIELD()
            float percentage;
        };
    }
}