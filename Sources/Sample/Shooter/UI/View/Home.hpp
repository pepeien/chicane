#pragma once

#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Grid/View.hpp>

#include "Sample/Shooter/UI/Component/Crosshair/Setting.hpp"
#include "Sample/Shooter/UI/Component/Telemetry.hpp"
#include "Sample/Shooter/UI/Component/Crosshair.hpp"

CH_GRID_TYPE(
    Template = "Assets/Sample/Shooter/UI/Views/Home/Index.grid",
    Style    = "Assets/Sample/Shooter/UI/Views/Home/Index.decal",
    Script   = "Assets/Sample/Shooter/UI/Views/Home/Index.flag",
    Alias    = (Sample::HomeView),
    Imports  = [ Telemetry, Crosshair ]
)
class HomeView : public Chicane::Grid::View
{
public:
    explicit HomeView(Chicane::Box::Engine* inBox);

protected:
    void onLoad() override;

public:
    CH_FIELD()
    CrosshairSetting crosshair;
};
