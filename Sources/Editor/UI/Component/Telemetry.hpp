#pragma once

#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Core/Xml.hpp>
#include <Chicane/Grid/Component/Container.hpp>
#include <Chicane/Runtime/Instance/Telemetry.hpp>

namespace Editor
{
    CH_GRID_TYPE(
        Template = "Assets/Editor/UI/Components/Telemetry/Index.grid",
        Style    = "Assets/Editor/UI/Components/Telemetry/Index.decal",
        Alias    = (Editor::Telemetry)
    )
    class Telemetry : public Chicane::Grid::Container
    {
    public:
        CH_CONSTRUCTOR()
        Telemetry(const Chicane::XmlNode& inNode);

    public:
        CH_FIELD()
        const Chicane::InstanceTelemetry* telemetry;
    };
}
