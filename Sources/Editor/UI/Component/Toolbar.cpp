#include "Editor/UI/Component/Toolbar.reflected.hpp"

#include <algorithm>
#include <typeindex>
#include <unordered_set>

#include <Chicane/Core/Input/Mouse/Button.hpp>
#include <Chicane/Core/Input/Mouse/Button/Event.hpp>
#include <Chicane/Core/Reflection/Type/Registry.hpp>
#include <Chicane/Core/Window/Event/Type.hpp>

#include "Editor/UI/Component/Header/Menu.hpp"
#include "Editor/UI/Component/ViewportSettings.hpp"
#include "Editor/UI/Prop.hpp"

#include <Chicane/Runtime/Scene/Actor/Pawn.hpp>
#include <Chicane/Runtime/Scene/Component/Camera.hpp>

#include "Editor/Application.hpp"
#include "Editor/UI/Pages/Viewport.hpp"

namespace Editor
{
    static Chicane::String typeTail(const Chicane::String& inName)
    {
        const std::size_t split = inName.lastOf(':');
        if (split == Chicane::String::npos)
        {
            return inName;
        }

        return inName.substr(split + 1);
    }

    static Chicane::String spawnTag(const Chicane::ReflectionTypeInfo& inType)
    {
        for (const Chicane::String& name : inType.getNames())
        {
            if (!name.contains("::"))
            {
                return name;
            }
        }

        return typeTail(inType.getName());
    }

    static HeaderMenuItem* findOrCreateMenu(HeaderMenuItem::List& inItems, const Chicane::String& inLabel)
    {
        for (HeaderMenuItem& item : inItems)
        {
            if (item.label.equals(inLabel))
            {
                return &item;
            }
        }

        HeaderMenuItem item = {};
        item.label          = inLabel;
        inItems.push_back(item);

        return &inItems.back();
    }

    static void sortMenuItems(HeaderMenuItem::List& inItems)
    {
        std::sort(
            inItems.begin(),
            inItems.end(),
            [](const HeaderMenuItem& inA, const HeaderMenuItem& inB) { return inA.label < inB.label; }
        );

        for (HeaderMenuItem& item : inItems)
        {
            sortMenuItems(item.children);
        }
    }

    Toolbar::Toolbar(const Chicane::XmlNode& inNode)
        : Chicane::Grid::Container(inNode),
          orientation(Chicane::String::sEmpty()),
          translateState(Chicane::String::sEmpty()),
          rotateState(Chicane::String::sEmpty()),
          scaleState(Chicane::String::sEmpty()),
          bIsSettingsOpen(false),
          bShouldShowSettingsHint(true),
          settingsState("idle"),
          bIsAddOpen(false),
          bShouldShowAddHint(true),
          addState("idle"),
          playState("idle"),
          pauseState("idle"),
          stopState("active"),
          menus({})
    {
        import <ViewportSettings>();
        import <HeaderMenu>();

        load("Assets/Editor/UI/Components/Toolbar/Index.grid", "Assets/Editor/UI/Components/Toolbar/Index.decal");

        setAttribute(Chicane::Grid::Component::FOCUSABLE_ATTRIBUTE_NAME, "true");

        initAddMenu();

        Prop::bind(this, ORIENTATION_ATTRIBUTE, orientation);
        Prop::bind(this, TRANSLATE_STATE_ATTRIBUTE, translateState);
        Prop::bind(this, ROTATE_STATE_ATTRIBUTE, rotateState);
        Prop::bind(this, SCALE_STATE_ATTRIBUTE, scaleState);
    }

    bool Toolbar::onEvent(const Chicane::WindowEvent& inEvent)
    {
        if (!bIsAddOpen || inEvent.type != Chicane::WindowEventType::MouseButtonUp || !inEvent.data)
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
            if (node->getId().equals(ADD_ANCHOR_ID))
            {
                return false;
            }

            if (node->isRoot())
            {
                break;
            }
        }

        closeAdd();

        return false;
    }

    void Toolbar::onTick(float inDeltaTime)
    {
        Chicane::Grid::Container::onTick(inDeltaTime);

        Prop::copy(this, ORIENTATION_ATTRIBUTE, orientation);
        Prop::copy(this, TRANSLATE_STATE_ATTRIBUTE, translateState);
        Prop::copy(this, ROTATE_STATE_ATTRIBUTE, rotateState);
        Prop::copy(this, SCALE_STATE_ATTRIBUTE, scaleState);

        settingsState     = bIsSettingsOpen ? "active" : "idle";
        bShouldShowSettingsHint = !bIsSettingsOpen;
        addState          = bIsAddOpen ? "active" : "idle";
        bShouldShowAddHint      = !bIsAddOpen;

        const std::shared_ptr<Chicane::Scene> scene    = Application::sInstance().getHomeScene();
        Chicane::Director*                    director = scene ? scene->getDirector() : nullptr;
        const bool                            bPlaying = director && director->isPlaying();
        const bool                            bPaused  = director && director->isPaused();

        playState  = bPlaying ? "active" : "idle";
        pauseState = bPaused ? "active" : "idle";
        stopState  = (!bPlaying && !bPaused) ? "active" : "idle";
    }

    void Toolbar::onBlur()
    {
        closeAdd();
    }

    void Toolbar::onTrackSave()
    {
        Prop::invoke(this, ON_TRACK_SAVE_ATTRIBUTE);
    }

    void Toolbar::onGizmoTranslate()
    {
        Prop::invoke(this, ON_GIZMO_TRANSLATE_ATTRIBUTE);
    }

    void Toolbar::onGizmoRotate()
    {
        Prop::invoke(this, ON_GIZMO_ROTATE_ATTRIBUTE);
    }

    void Toolbar::onGizmoScale()
    {
        Prop::invoke(this, ON_GIZMO_SCALE_ATTRIBUTE);
    }

    void Toolbar::onSettingsToggle()
    {
        closeAdd();

        bIsSettingsOpen = !bIsSettingsOpen;
    }

    void Toolbar::closeSettings()
    {
        bIsSettingsOpen = false;
    }

    void Toolbar::onAddToggle()
    {
        closeSettings();

        if (bIsAddOpen)
        {
            closeAdd();

            return;
        }

        bIsAddOpen = true;
    }

    void Toolbar::closeAdd()
    {
        if (!bIsAddOpen)
        {
            closeAddMenus();

            return;
        }

        bIsAddOpen = false;

        closeAddMenus();
    }

    void Toolbar::onPlay()
    {
        const std::shared_ptr<Chicane::Scene> scene = Application::sInstance().getHomeScene();
        if (!scene)
        {
            return;
        }

        Page::Viewport* page = Page::findViewport(getRoot());

        scene->runOnOwner(
            [scene, page]()
            {
                if (Chicane::Director* director = scene->getDirector())
                {
                    director->play();
                }

                Chicane::Controller* controller = Application::sInstance().getInstance().getController();
                if (controller)
                {
                    const Chicane::APawn* current = controller->getPawn<Chicane::APawn>();
                    const bool bHasLevelPawn = static_cast<bool>(current && !current->isTransient());
                    if (!bHasLevelPawn)
                    {
                        for (Chicane::Actor* actor : scene->getActors())
                        {
                            Chicane::APawn* candidate = dynamic_cast<Chicane::APawn*>(actor);
                            if (!candidate || candidate->isTransient())
                            {
                                continue;
                            }

                            controller->attachTo(candidate);

                            for (Chicane::CCamera* camera : scene->getComponents<Chicane::CCamera>())
                            {
                                if (!camera)
                                {
                                    continue;
                                }

                                camera->deactivate();
                            }

                            for (Chicane::Object* attachment : candidate->getAttachments())
                            {
                                Chicane::CCamera* camera = dynamic_cast<Chicane::CCamera*>(attachment);
                                if (!camera)
                                {
                                    continue;
                                }

                                camera->activate();
                            }

                            break;
                        }
                    }
                }

                if (Chicane::Window* window = Application::sInstance().getWindow())
                {
                    window->focus();
                }

                if (page)
                {
                    page->clipCursor();
                }
            }
        );
    }

    void Toolbar::onPause()
    {
        const std::shared_ptr<Chicane::Scene> scene = Application::sInstance().getHomeScene();
        if (!scene)
        {
            return;
        }

        Chicane::Director* director = scene->getDirector();
        if (!director || !director->isPlaying())
        {
            return;
        }

        director->pause();

        if (Page::Viewport* page = Page::findViewport(getRoot()))
        {
            page->releaseCursor();
        }
    }

    void Toolbar::onStop()
    {
        const std::shared_ptr<Chicane::Scene> scene = Application::sInstance().getHomeScene();
        if (!scene)
        {
            return;
        }

        if (Chicane::Director* director = scene->getDirector())
        {
            director->stop();
        }

        if (Page::Viewport* page = Page::findViewport(getRoot()))
        {
            page->releaseCursor();
        }

        scene->runOnOwner(
            [scene]()
            {
                Application::sInstance().possess(scene);
                Application::sInstance().bindViewTarget(scene, scene.get());
            }
        );
    }

    void Toolbar::onSpawn(Chicane::String inTypeName)
    {
        closeAdd();

        Prop::invoke(this, ON_SPAWN_ATTRIBUTE, inTypeName);
    }

    void Toolbar::initAddMenu()
    {
        menus.clear();

        std::unordered_set<std::type_index> seen;

        for (const auto& [name, type] : Chicane::ReflectionTypeRegistry::sInstance().getAll())
        {
            if (type.getGroup().isEmpty() || type.constructors.empty())
            {
                continue;
            }

            if (type.typeIndex.has_value() && !seen.insert(type.typeIndex.value()).second)
            {
                continue;
            }

            const std::vector<Chicane::String> path = type.getGroup().split(" | ");
            if (path.empty())
            {
                continue;
            }

            if (path.front().trim().equals("Transform"))
            {
                continue;
            }

            const Chicane::String tag = spawnTag(type);
            if (tag.isEmpty())
            {
                continue;
            }

            HeaderMenuItem::List* level = &menus;
            for (std::size_t i = 0; i < path.size(); i++)
            {
                const Chicane::String label = path[i].trim();
                if (label.isEmpty())
                {
                    continue;
                }

                HeaderMenuItem* node = findOrCreateMenu(*level, label);
                if (i + 1 == path.size())
                {
                    node->action = "onSpawn(\"" + tag + "\")";

                    continue;
                }

                level = &node->children;
            }
        }

        sortMenuItems(menus);
    }

    void Toolbar::closeAddMenus()
    {
        for (Chicane::Grid::Component* child : getChildrenFlat())
        {
            if (HeaderMenu* menu = dynamic_cast<HeaderMenu*>(child))
            {
                menu->close();
            }
        }
    }
}
