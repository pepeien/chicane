#include "Sample/Shooter/UI/Component/Telemetry.reflected.hpp"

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

void Telemetry::refresh()
{
    Chicane::Instance* instance = nullptr;
    for (Chicane::Grid::Component* node = this; node; node = node->getParent())
    {
        if (Chicane::Grid::View* view = dynamic_cast<Chicane::Grid::View*>(node))
        {
            instance = view->getInstance();

            break;
        }
    }

    if (!instance)
    {
        return;
    }

    telemetry = &instance->getTelemetry();

    Chicane::Grid::Container::refresh();
}
