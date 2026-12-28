#pragma once

#include <Chicane/Box.hpp>
#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Grid/View.hpp>
#include <Chicane/Runtime/Instance/Telemetry.hpp>

#include "Sample/Shooter/UI/Component/Crosshair/Setting.hpp"
#include "Sample/Shooter/UI/Component/Telemetry.hpp"
#include "Sample/Shooter/UI/Component/Crosshair.hpp"

CH_GRID_TYPE(
    Template = "Assets/Sample/Shooter/UI/Views/Home/Index.grid",
    Style    = "Assets/Sample/Shooter/UI/Views/Home/Index.decal",
    Alias    = (Sample::HomeView),
    Imports  = [ Telemetry, Crosshair ]
)
class HomeView : public Chicane::Grid::View
{
public:
    explicit HomeView(Chicane::Box::Engine* inBox);

public:
    CH_FUNCTION()
    void onRestart();

public:
    void tick(float inDelta) override;

    void enqueueFromScene(const Chicane::Script::Event& inEvent) override;

protected:
    void onLoad() override;

public:
    CH_FIELD()
    CrosshairSetting crosshair;

    CH_FIELD()
    const Chicane::InstanceTelemetry* telemetry;

    CH_FIELD()
    Chicane::String score;

    CH_FIELD()
    bool bVictory;
};
