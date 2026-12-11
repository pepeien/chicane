#include "Editor/UI/Component/ViewportSettings.reflected.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include <Chicane/Core/Input/Mouse/Button.hpp>
#include <Chicane/Core/Input/Mouse/Button/Event.hpp>
#include <Chicane/Core/Math/Vec/Vec2.hpp>
#include <Chicane/Core/Window/Event/Type.hpp>
#include <Chicane/Core/Xml.hpp>
#include <Chicane/Runtime/Application.hpp>
#include <Chicane/Runtime/Instance.hpp>

#include "Editor/Application.hpp"
#include "Editor/UI/Prop.hpp"
#include "Editor/Viewport/Overlay.hpp"

namespace Editor
{
    static Chicane::String formatFloat(float inValue)
    {
        return Chicane::String::sSprint("%.3f", inValue);
    }

    static Chicane::String formatUint(float inValue)
    {
        return Chicane::String::sSprint("%u", static_cast<unsigned int>(std::max(inValue, 1.0f)));
    }

    ViewportSettings::ViewportSettings(const Chicane::XmlNode& inNode)
        : Chicane::Grid::Container(inNode),
          bIsVisible(false),
          bShouldShowFill(true),
          bShouldShowLit(true),
          bShouldShowHdr(false),
          bIsGridEnabled(true),
          bIsGridAxisX(true),
          bIsGridAxisY(true),
          bIsGridAxisZ(true),
          axisXState("on"),
          axisYState("on"),
          axisZState("on"),
          gridColor(Chicane::Vec3::sZero()),
          gridScale(0.5f),
          gridDivisions(10.0f),
          gridScaleText(Chicane::String::sEmpty()),
          gridDivisionsText(Chicane::String::sEmpty()),
          bShouldShowWireframe(false),
          bShouldShowBounds(false),
          geometryColor(Chicane::Vec4::sZero()),
          bShouldShowOutline(true),
          outlinerColor(Chicane::Vec3::sZero()),
          bShouldShowCollider(false),
          physicsColor(Chicane::Vec4::sZero()),
          bShouldShowBones(false),
          boneColor(Chicane::Vec3::sZero()),
          bShouldShowTracer(false),
          tracerColor(Chicane::Vec4::sZero())
    {
        const ViewportOverlay& overlay = ViewportOverlay::sInstance();
        bIsGridEnabled                   = overlay.bIsGridEnabled;
        bIsGridAxisX                     = overlay.bIsGridAxisX;
        bIsGridAxisY                     = overlay.bIsGridAxisY;
        bIsGridAxisZ                     = overlay.bIsGridAxisZ;
        gridColor                      = overlay.gridColor;
        gridScale                      = overlay.gridScale;
        gridDivisions                  = overlay.gridDivisions;
        geometryColor                  = overlay.geometryColor;
        outlinerColor                  = overlay.outlinerColor;
        physicsColor                   = overlay.physicsColor;
        boneColor                      = overlay.boneColor;
        tracerColor                    = overlay.tracerColor;

        load(
            "Assets/Editor/UI/Components/ViewportSettings/Index.grid",
            "Assets/Editor/UI/Components/ViewportSettings/Index.decal"
        );

        Prop::bind(this, IS_OPEN_ATTRIBUTE, bIsVisible);
        refreshFieldText();
        refreshAxisState();
    }

    bool ViewportSettings::onEvent(const Chicane::WindowEvent& inEvent)
    {
        if (!bIsVisible || inEvent.type != Chicane::WindowEventType::MouseButtonUp || !inEvent.data)
        {
            return false;
        }

        const Chicane::Input::MouseButtonEvent event =
            *static_cast<const Chicane::Input::MouseButtonEvent*>(inEvent.data);
        if (event.button != Chicane::Input::MouseButton::Left)
        {
            return false;
        }

        Chicane::Grid::Component* hit = hasRoot() ? getRoot()->getHitAt(event.location) : nullptr;
        if (containsNode(hit))
        {
            return false;
        }

        for (Chicane::Grid::Component* node = hit; node != nullptr; node = node->getParent())
        {
            if (node->getId().equals(ANCHOR_ID))
            {
                return false;
            }

            if (node->isRoot())
            {
                break;
            }
        }

        close();

        return false;
    }

    void ViewportSettings::onTick(float inDeltaTime)
    {
        Prop::copy(this, IS_OPEN_ATTRIBUTE, bIsVisible);
        Chicane::Grid::Container::onTick(inDeltaTime);
        syncFlags();
        applyOverlay();
        refreshAxisState();
    }

    void ViewportSettings::refreshPosition()
    {
        Chicane::Grid::Container::refreshPosition();

        Chicane::Grid::Component* anchor = findAnchor();
        if (!anchor)
        {
            return;
        }

        const Chicane::Vec2 current = getPosition();
        const Chicane::Vec2 target(anchor->getPosition().x, anchor->getPosition().y + anchor->getSize().y + 6.0f);

        addPosition(target.x - current.x, target.y - current.y);
    }

    Chicane::Grid::Component* ViewportSettings::findAnchor() const
    {
        for (Chicane::Grid::Component* origin = getParent(); origin != nullptr; origin = origin->getParent())
        {
            if (origin->getId().equals(ANCHOR_ID))
            {
                return origin;
            }

            for (Chicane::Grid::Component* child : origin->getChildren())
            {
                if (child && child->getId().equals(ANCHOR_ID))
                {
                    return child;
                }
            }

            if (origin->isRoot())
            {
                break;
            }
        }

        return nullptr;
    }

    void ViewportSettings::close()
    {
        bIsVisible = false;
        Prop::invoke(this, ON_CLOSE_ATTRIBUTE);
    }

    void ViewportSettings::onFillInput()
    {
        setFeature(Chicane::Renderer::RendererFeature::Fill, bShouldShowFill);
    }

    void ViewportSettings::onLitInput()
    {
        setFeature(Chicane::Renderer::RendererFeature::Light, bShouldShowLit);
    }

    void ViewportSettings::onHdrInput()
    {
        setFeature(Chicane::Renderer::RendererFeature::HDR, bShouldShowHdr);
    }

    void ViewportSettings::onGridInput()
    {
        applyOverlay();
    }

    void ViewportSettings::onAxisX()
    {
        bIsGridAxisX = !bIsGridAxisX;
        refreshAxisState();
        applyOverlay();
    }

    void ViewportSettings::onAxisY()
    {
        bIsGridAxisY = !bIsGridAxisY;
        refreshAxisState();
        applyOverlay();
    }

    void ViewportSettings::onAxisZ()
    {
        bIsGridAxisZ = !bIsGridAxisZ;
        refreshAxisState();
        applyOverlay();
    }

    void ViewportSettings::onGridScaleInput()
    {
        gridScale = std::max(gridScale, 0.001f);
        applyOverlay();
    }

    void ViewportSettings::onGridDivisionsInput()
    {
        gridDivisions = std::max(gridDivisions, 1.0f);
        applyOverlay();
    }

    void ViewportSettings::onGridColorInput()
    {
        applyOverlay();
    }

    void ViewportSettings::onWireframeInput()
    {
        setFeature(Chicane::Renderer::RendererFeature::Wireframe, bShouldShowWireframe);
    }

    void ViewportSettings::onBoundsInput()
    {
        setFeature(Chicane::Renderer::RendererFeature::Bounds, bShouldShowBounds);
    }

    void ViewportSettings::onGeometryColorInput()
    {
        applyOverlay();
    }

    void ViewportSettings::onOutlineInput()
    {
        setFeature(Chicane::Renderer::RendererFeature::Outline, bShouldShowOutline);
    }

    void ViewportSettings::onOutlinerColorInput()
    {
        applyOverlay();
    }

    void ViewportSettings::onColliderInput()
    {
        setFeature(Chicane::Renderer::RendererFeature::Colliders, bShouldShowCollider);
    }

    void ViewportSettings::onPhysicsColorInput()
    {
        applyOverlay();
    }

    void ViewportSettings::onBonesInput()
    {
        setFeature(Chicane::Renderer::RendererFeature::Skeletons, bShouldShowBones);
    }

    void ViewportSettings::onBonesColorInput()
    {
        applyOverlay();
    }

    void ViewportSettings::onTracerInput()
    {
        setFeature(Chicane::Renderer::RendererFeature::Traces, bShouldShowTracer);
    }

    void ViewportSettings::onTracerColorInput()
    {
        applyOverlay();
    }

    Chicane::Renderer::Instance* ViewportSettings::getRenderer() const
    {
        return Application::sInstance().getInstance().getRenderer();
    }

    void ViewportSettings::syncFlags()
    {
        const Chicane::Renderer::Instance* renderer = getRenderer();

        bShouldShowFill      = renderer && renderer->hasFeature(Chicane::Renderer::RendererFeature::Fill);
        bShouldShowLit       = renderer && renderer->hasFeature(Chicane::Renderer::RendererFeature::Light);
        bShouldShowHdr       = renderer && renderer->hasFeature(Chicane::Renderer::RendererFeature::HDR);
        bShouldShowWireframe = renderer && renderer->hasFeature(Chicane::Renderer::RendererFeature::Wireframe);
        bShouldShowBounds    = renderer && renderer->hasFeature(Chicane::Renderer::RendererFeature::Bounds);
        bShouldShowOutline   = renderer && renderer->hasFeature(Chicane::Renderer::RendererFeature::Outline);
        bShouldShowCollider  = renderer && renderer->hasFeature(Chicane::Renderer::RendererFeature::Colliders);
        bShouldShowBones     = renderer && renderer->hasFeature(Chicane::Renderer::RendererFeature::Skeletons);
        bShouldShowTracer    = renderer && renderer->hasFeature(Chicane::Renderer::RendererFeature::Traces);
    }

    void ViewportSettings::applyOverlay()
    {
        ViewportOverlay& overlay = ViewportOverlay::sInstance();
        overlay.bIsGridEnabled     = bIsGridEnabled;
        overlay.bIsGridAxisX       = bIsGridAxisX;
        overlay.bIsGridAxisY       = bIsGridAxisY;
        overlay.bIsGridAxisZ       = bIsGridAxisZ;
        overlay.gridColor        = gridColor;
        overlay.gridScale        = std::max(gridScale, 0.001f);
        overlay.gridDivisions    = std::max(gridDivisions, 1.0f);
        overlay.geometryColor    = geometryColor;
        overlay.outlinerColor    = outlinerColor;
        overlay.physicsColor     = physicsColor;
        overlay.boneColor        = boneColor;
        overlay.tracerColor      = tracerColor;
    }

    void ViewportSettings::setFeature(Chicane::Renderer::RendererFeature inFeature, bool bInIsEnabled)
    {
        Chicane::Renderer::Instance* renderer = getRenderer();
        if (!renderer)
        {
            return;
        }

        const bool bHasEnabled = static_cast<bool>(bInIsEnabled);

        if (bHasEnabled)
        {
            renderer->enableFeature(inFeature);
        }

        if (!bHasEnabled)
        {
            renderer->disableFeature(inFeature);
        }
    }

    void ViewportSettings::refreshFieldText()
    {
        gridScaleText     = formatFloat(gridScale);
        gridDivisionsText = formatUint(gridDivisions);
    }

    void ViewportSettings::refreshAxisState()
    {
        axisXState = bIsGridAxisX ? "on" : "off";
        axisYState = bIsGridAxisY ? "on" : "off";
        axisZState = bIsGridAxisZ ? "on" : "off";
    }
}
