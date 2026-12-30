#include "Sample/Shooter/UI/View/Home.reflected.hpp"

HomeView::HomeView(Chicane::Box::Engine* inBox)
    : Chicane::Grid::View(inBox),
      crosshair()
{}

void HomeView::onLoad()
{
    bindHost(this);
}
