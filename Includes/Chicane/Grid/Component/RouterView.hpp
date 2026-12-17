#pragma once

#include <vector>

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Grid/Component/Container.hpp"
#include "Chicane/Grid/Component/RouterView/MountedPage.hpp"
#include "Chicane/Grid/Route.hpp"

namespace Chicane
{
    namespace Grid
    {
        CH_TYPE(Manual)
        class CHICANE_GRID RouterView : public Container
        {
        public:
            CH_CONSTRUCTOR()
            RouterView(const XmlNode& inNode);

        public:
            void tick(float inDeltaTime) override;

        protected:
            void refreshSize() override;

        private:
            void syncRoute();
            void applyVisibility();
            void mount(const Route& inRoute);
            Component* findPage(const String& inPath) const;

        public:
            static constexpr inline const char* TAG_ID = "RouterView";

        private:
            String                   m_mounted;
            std::vector<RouterViewMountedPage> m_pages;
        };
    }
}
