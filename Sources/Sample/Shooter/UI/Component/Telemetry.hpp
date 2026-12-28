#pragma once

#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Core/Xml.hpp>
#include <Chicane/Grid/Component/Container.hpp>
#include <Chicane/Runtime/Instance/Telemetry.hpp>

CH_GRID_TYPE(
    Template = "Assets/Sample/Shooter/UI/Components/Telemetry/Index.grid",
    Style    = "Assets/Sample/Shooter/UI/Components/Telemetry/Index.decal",
    Alias    = (Sample::Telemetry)
)
class Telemetry : public Chicane::Grid::Container
{
public:
    CH_CONSTRUCTOR()
    Telemetry(const Chicane::XmlNode& inNode);

protected:
    void onTick(float inDeltaTime) override;

public:
    CH_FIELD()
    const Chicane::InstanceTelemetry* telemetry;
};
