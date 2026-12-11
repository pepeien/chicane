#pragma once

#include <Chicane/Core/Math/Vec/Vec4.hpp>
#include <Chicane/Renderer/Layer/Scene/Line.hpp>

#include "Editor/Viewport/Overlay.hpp"

namespace Editor
{
    class LLine : public Chicane::Renderer::LSceneLine
    {
    public:
        static constexpr inline const char* LAYER_ID = "Editor_Scene_Line";

    public:
        LLine()
            : Chicane::Renderer::LSceneLine(LAYER_ID)
        {}

    protected:
        Chicane::Vec4 getWireframeColor() const override { return ViewportOverlay::sInstance().geometryColor; }

        Chicane::Vec4 getOutlineColor() const override
        {
            return Chicane::Vec4(ViewportOverlay::sInstance().outlinerColor, 1.0f);
        }
    };
}
