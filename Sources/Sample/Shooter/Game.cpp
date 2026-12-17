#include "Sample/Shooter/Game.hpp"

#include <Chicane/Runtime/Application.hpp>
#include <Chicane/Runtime/Instance.hpp>

#include "Sample/Shooter/Director.hpp"
#include "Sample/Shooter/Scene.hpp"
#include "Sample/Shooter/UI/View/Home.hpp"

namespace Game
{
    void boot()
    {
        Chicane::Instance& instance = Chicane::Application::sInstance().getInstance();
        instance.setScene<Scene>();
        instance.setView<HomeView>();

        const std::shared_ptr<Chicane::Scene> scene = instance.getScene();
        if (!scene)
        {
            return;
        }

        if (ShooterDirector* director = scene->getDirector<ShooterDirector>())
        {
            director->publishScore();
        }
    }
}
