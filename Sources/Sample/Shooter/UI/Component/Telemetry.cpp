#include "Sample/Shooter/UI/Component/Telemetry.reflected.hpp"

#include <Chicane/Grid/Component/Container.hpp>
#include <Chicane/Grid/Component/View.hpp>
#include <Chicane/Runtime/Instance.hpp>

Telemetry::Telemetry(const Chicane::XmlNode& inNode)
    : Chicane::Grid::Container(inNode),
      telemetry(nullptr)
{
    load(
        "Assets/Sample/Shooter/UI/Components/Telemetry/Index.grid",
        "Assets/Sample/Shooter/UI/Components/Telemetry/Index.decal"
    );
}

void Telemetry::onTick(float inDeltaTime)
{
    Chicane::Grid::Container::onTick(inDeltaTime);

    telemetry = nullptr;
    if (Chicane::Grid::View* view = Chicane::Grid::asView(this))
    {
        if (Chicane::Instance* instance = view->getInstance())
        {
            telemetry = &instance->getTelemetry();
        }
    }
}
