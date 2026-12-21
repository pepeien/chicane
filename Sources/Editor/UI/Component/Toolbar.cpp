#include "Editor/UI/Component/Toolbar.reflected.hpp"

#include <cstdio>
#include <algorithm>
#include <unordered_set>

#include <Chicane/Core/Log.hpp>
#include <Chicane/Core/Tracer.hpp>
#include <Chicane/Core/Input/Mouse/Button.hpp>
#include <Chicane/Core/Input/Mouse/Button/Event.hpp>
#include <Chicane/Core/Reflection/Type/Registry.hpp>
#include <Chicane/Core/Window/Event/Type.hpp>
#include "Editor/UI/Component/Header/Menu.hpp"
#include "Editor/UI/Component/ViewportSettings.hpp"
#include "Editor/UI/Prop.hpp"

#include "Editor/Scene.hpp"
#include "Editor/Tool.hpp"
#include "Editor/UI/Pages/Viewport.hpp"
#include "Editor/UI/View/Home.hpp"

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
        CH_TRACER_SCOPE_SLICE("Editor", "Toolbar", "Tick");

        Chicane::Grid::Container::onTick(inDeltaTime);

        Prop::copy(this, ORIENTATION_ATTRIBUTE, orientation);
        Prop::copy(this, TRANSLATE_STATE_ATTRIBUTE, translateState);
        Prop::copy(this, ROTATE_STATE_ATTRIBUTE, rotateState);
        Prop::copy(this, SCALE_STATE_ATTRIBUTE, scaleState);

        const Chicane::String nextSettings = bIsSettingsOpen ? "active" : "idle";
        if (!settingsState.equals(nextSettings))
        {
            settingsState = nextSettings;
        }
        bShouldShowSettingsHint = !bIsSettingsOpen;

        const Chicane::String nextAdd = bIsAddOpen ? "active" : "idle";
        if (!addState.equals(nextAdd))
        {
            addState = nextAdd;
        }
        bShouldShowAddHint = !bIsAddOpen;

        const std::shared_ptr<Chicane::Scene> scene    = Tool::sInstance().getHomeScene();
        Chicane::Director*                    director = scene ? scene->getDirector() : nullptr;
        const bool                            bPlaying = director && director->isPlaying();
        const bool                            bPaused  = director && director->isPaused();

        const Chicane::String nextPlay  = bPlaying ? "active" : "idle";
        const Chicane::String nextPause = bPaused ? "active" : "idle";
        const Chicane::String nextStop  = (!bPlaying && !bPaused) ? "active" : "idle";
        if (!playState.equals(nextPlay))
        {
            playState = nextPlay;
        }
        if (!pauseState.equals(nextPause))
        {
            pauseState = nextPause;
        }
        if (!stopState.equals(nextStop))
        {
            stopState = nextStop;
        }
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

    static void clearHomeSelection()
    {
        const std::shared_ptr<HomeView> home = std::dynamic_pointer_cast<HomeView>(Tool::sInstance().getView());
        if (!home)
        {
            return;
        }

        home->onItemSelection(nullptr);
    }

    void Toolbar::onPlay()
    {
        const std::shared_ptr<Chicane::Scene> scene = Tool::sInstance().getHomeScene();
        if (!scene)
        {
            return;
        }

        clearHomeSelection();

        Toolbar* self = this;
        scene->runOnOwner(
            [scene, self]()
            {
                try
                {
                    scene->syncTrackDirector();

                    Chicane::Director* director = scene->getDirector();
                    if (!director || director->isPlaying())
                    {
                        return;
                    }

                    if (director->isPaused())
                    {
                        director->play();

                        return;
                    }

                    try
                    {
                        self->m_playCapture     = scene->capture();
                        self->m_bHasPlayCapture = true;
                    }
                    catch (const std::exception& exception)
                    {
                        self->m_bHasPlayCapture = false;
                        Chicane::Log::warning(Chicane::String("Play snapshot failed: ") + exception.what());
                    }

                    if (Scene* editor = dynamic_cast<Scene*>(scene.get()))
                    {
                        editor->setSelection(nullptr);
                    }

                    director->load();
                }
                catch (const std::exception& exception)
                {
                    std::fprintf(stderr, "Play failed: %s\n", exception.what());
                    Chicane::Log::warning(Chicane::String("Play failed: ") + exception.what());
                }
            }
        );

        if (Chicane::Window* window = Tool::sInstance().getWindow())
        {
            window->focus();
            window->setMouseClip(Tool::sInstance().getViewportRect(), true);
        }
    }

    void Toolbar::onPause()
    {
        const std::shared_ptr<Chicane::Scene> scene = Tool::sInstance().getHomeScene();
        if (!scene)
        {
            return;
        }

        scene->runOnOwner(
            [scene]()
            {
                Chicane::Director* director = scene->getDirector();
                if (!director || !director->isPlaying())
                {
                    return;
                }

                director->pause();
            }
        );
    }

    void Toolbar::onStop()
    {
        const std::shared_ptr<Chicane::Scene> scene = Tool::sInstance().getHomeScene();
        if (!scene)
        {
            return;
        }

        clearHomeSelection();

        Toolbar* self = this;
        scene->runOnOwner(
            [scene, self]()
            {
                if (Chicane::Director* director = scene->getDirector())
                {
                    director->unload();
                }

                if (Scene* editor = dynamic_cast<Scene*>(scene.get()))
                {
                    editor->setSelection(nullptr);
                }

                if (self->m_bHasPlayCapture)
                {
                    scene->restore(self->m_playCapture);
                    self->m_playCapture.reset();
                    self->m_bHasPlayCapture = false;
                }

                Tool::sInstance().possess(scene);
                Tool::sInstance().bindViewTarget(scene, scene.get());
                Tool::sInstance().getInstance().getSmoke().clear();
            }
        );

        if (Chicane::Window* window = Tool::sInstance().getWindow())
        {
            window->blur();
            window->setMouseClip({}, false);
        }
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
                const Chicane::String label = path.at(i).trim();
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
