#pragma once

#include <Chicane/Core/Reflection.hpp>
#include <Chicane/Grid/Component.hpp>

namespace Editor
{
    CH_GRID_TYPE(
        Template = "Assets/Editor/UI/Components/Logo/Index.grid",
        Style    = "Assets/Editor/UI/Components/Logo/Index.decal",
        Alias    = (Editor::Logo)
    )
    class Logo : public Chicane::Grid::Component
    {
    public:
        CH_CONSTRUCTOR()
        Logo(const Chicane::XmlNode& inNode);
    };
}