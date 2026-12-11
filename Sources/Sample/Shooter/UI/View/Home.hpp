#pragma once

#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Grid/Component/View.hpp>

#include "Sample/Shooter/UI/Component/Crosshair/Setting.hpp"

namespace Chicane
{
    namespace Box
    {
        class Engine;
    }
}

CH_TYPE(Type = (Manual), Alias = (Sample::HomeView))
class HomeView : public Chicane::Grid::View
{
public:
    explicit HomeView(Chicane::Box::Engine* inBox);

public:
    CH_FIELD()
    CrosshairSetting crosshair;
};
