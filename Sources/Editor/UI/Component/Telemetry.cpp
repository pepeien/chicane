#include "Editor/UI/Component/Telemetry.reflected.hpp"

#include "Editor/Application.hpp"

namespace Editor
{
    Telemetry::Telemetry(const Chicane::XmlNode& inNode)
        : Chicane::Grid::Container(inNode),
          telemetry(&Application::sInstance().getInstance().getTelemetry())
    {
        load("Assets/Editor/UI/Components/Telemetry/Index.grid", "Assets/Editor/UI/Components/Telemetry/Index.decal");
    }
}
