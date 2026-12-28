#include "Sample/Shooter/UI/View/Home.reflected.hpp"

#include <Chicane/Runtime/Instance.hpp>
#include <Chicane/Runtime/Scene.hpp>

HomeView::HomeView(Chicane::Box::Engine* inBox)
    : Chicane::Grid::View(inBox),
      crosshair(),
      telemetry(nullptr),
      score("Score 0 / 0"),
      bVictory(false)
{
    include(
        "Sample::Telemetry",
        "Assets/Sample/Shooter/UI/Components/Telemetry/Index.grid",
        "Assets/Sample/Shooter/UI/Components/Telemetry/Index.decal"
    );
    include(
        "Sample::Crosshair",
        "Assets/Sample/Shooter/UI/Components/Crosshair/Index.grid",
        "Assets/Sample/Shooter/UI/Components/Crosshair/Index.decal"
    );

    load("Assets/Sample/Shooter/UI/Views/Home/Index.grid", "Assets/Sample/Shooter/UI/Views/Home/Index.decal");
    bindHost(this);
}

void HomeView::tick(float inDelta)
{
    if (Chicane::Instance* instance = getInstance())
    {
        telemetry = &instance->getTelemetry();
    }

    setClassToken("victory", "--shown", bVictory);
    setText("score", score);
    Chicane::Grid::View::tick(inDelta);
}

void HomeView::enqueueFromScene(const Chicane::Script::Event& inEvent)
{
    if (inEvent.name.equals("score"))
    {
        score = "Score " + inEvent.data;
        return;
    }

    if (inEvent.name.equals("victory"))
    {
        bVictory = true;
    }
}

void HomeView::onRestart()
{
    bVictory = false;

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
