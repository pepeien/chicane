#include "Sample/Shooter/UI/View/Home.reflected.hpp"

#include <Chicane/Runtime/Instance.hpp>
#include <Chicane/Runtime/Scene.hpp>

#include "Sample/Shooter/UI/Component/Crosshair.hpp"
#include "Sample/Shooter/UI/Component/Telemetry.hpp"

HomeView::HomeView(Chicane::Box::Engine* inBox)
    : Chicane::Grid::View(inBox),
      crosshair()
{
    import <Crosshair>();
    import <Telemetry>();

    load("Assets/Sample/Shooter/UI/Views/Home/Index.grid", "Assets/Sample/Shooter/UI/Views/Home/Index.decal");
}

void HomeView::onRestart()
{
    Chicane::Instance* instance = getInstance();
    if (!instance)
    {
        return;
    }

    const std::shared_ptr<Chicane::Scene> scene = instance->getScene();
    if (!scene)
    {
        return;
    }

    scene->send("restart");
}
