#pragma once

#include <Chicane/Box.hpp>
#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Grid/View.hpp>
#include <Chicane/Runtime/Instance/Telemetry.hpp>

#include "Sample/Shooter/UI/Component/Crosshair/Setting.hpp"

CH_TYPE(Type = (Manual), Alias = (Sample::HomeView))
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
