#include "Sample/Shooter/UI/Component/Telemetry.reflected.hpp"

#include <Chicane/Runtime/Application.hpp>

Telemetry::Telemetry(const Chicane::XmlNode& inNode)
    : Chicane::Grid::Container(inNode),
      telemetry(&Chicane::Application::sInstance().getInstance().getTelemetry())
{
    load(
        "Assets/Sample/Shooter/UI/Components/Telemetry/Index.grid",
        "Assets/Sample/Shooter/UI/Components/Telemetry/Index.decal"
    );
}
