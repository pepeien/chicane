#include "Editor/UI/View/Home.reflected.hpp"

#include "Editor/Actor/Character.hpp"

#include <cstdlib>
#include <exception>

#include <Chicane/Box/Asset/Type.hpp>
#include <Chicane/Box/Mesh.hpp>
#include <Chicane/Core/Color.hpp>
#include <Chicane/Core/FileSystem.hpp>
#include <Chicane/Core/FileSystem/File/Dialog.hpp>
#include <Chicane/Core/FileSystem/Item/Type.hpp>
#include <Chicane/Core/Input/Keyboard/Button.hpp>
#include <Chicane/Core/Input/Mouse/Button.hpp>
#include <Chicane/Core/Input/Status.hpp>
#include <Chicane/Core/Math/Rotator.hpp>
#include <Chicane/Core/Math/Vec/Vec3.hpp>
#include <Chicane/Core/Reflection/Enum/Registry.hpp>
#include <Chicane/Core/Reflection/Type/Field/Acessor.hpp>
#include <Chicane/Core/Reflection/Type/Info.hpp>
#include <Chicane/Core/Reflection/Type/Registry.hpp>
#include <Chicane/Core/Window.hpp>
#include <Chicane/Grid/Component/Viewport.hpp>
#include <Chicane/Runtime/Instance.hpp>
#include <Chicane/Runtime/Scene/Director.hpp>
#include <Chicane/Runtime/Scene/Trace/Request.hpp>
#include <Chicane/Runtime/Scene/Actor/Camera.hpp>
#include <Chicane/Runtime/Scene/Actor/Light.hpp>
#include <Chicane/Runtime/Scene/Actor/Pawn.hpp>
#include <Chicane/Runtime/Scene/Actor/Pawn/Character.hpp>
#include <Chicane/Runtime/Scene/Actor/Sky.hpp>
#include <Chicane/Runtime/Scene/Actor/Sound.hpp>
#include <Chicane/Runtime/Scene/Component.hpp>
#include <Chicane/Runtime/Scene/Component/Camera.hpp>
#include <Chicane/Runtime/Scene/Component/Light.hpp>
#include <Chicane/Runtime/Scene/Component/Mesh.hpp>
#include <Chicane/Runtime/Scene/Component/Physics.hpp>
#include <Chicane/Runtime/Scene/Component/Sound.hpp>
#include <Chicane/Runtime/Scene/Component/View.hpp>
#include <Chicane/Runtime/Track.hpp>

#include "Editor/Component/Gizmo.hpp"
#include "Editor/Scene.hpp"
#include "Editor/Tool.hpp"
#include "Editor/Viewer/Scene.hpp"
#include "Editor/UI/Component/Asset/Manager.hpp"
#include "Editor/UI/Component/Attributes.hpp"
#include "Editor/UI/Component/Console.hpp"
#include "Editor/UI/Component/Explorer.hpp"
#include "Editor/UI/Component/Header.hpp"
#include "Editor/UI/Component/Outliner.hpp"
#include "Editor/UI/Component/Toolbar.hpp"
#include "Editor/UI/Pages/Viewport.hpp"
#include "Editor/UI/Component/Telemetry.hpp"

#include <Chicane/Core/Tracer.hpp>

namespace Editor
{
    static constexpr inline const char* OUTLINER_EXPAND_LEAF      = "leaf";
    static constexpr inline const char* OUTLINER_EXPAND_COLLAPSED = "collapsed";
    static constexpr inline const char* OUTLINER_EXPAND_EXPANDED  = "expanded";
    static constexpr inline const char* OUTLINER_SELECTED         = "selected";

    static constexpr inline const char* OUTLINER_ICON_ACTOR     = "Person";
    static constexpr inline const char* OUTLINER_ICON_PAWN      = "PersonSimpleRun";
    static constexpr inline const char* OUTLINER_ICON_CHARACTER = "PersonSimpleThrow";
    static constexpr inline const char* OUTLINER_ICON_SKY       = "Globe";
    static constexpr inline const char* OUTLINER_ICON_MESH      = "Cube";
    static constexpr inline const char* OUTLINER_ICON_LIGHT     = "Lightbulb";
    static constexpr inline const char* OUTLINER_ICON_SOUND     = "SpeakerHigh";
    static constexpr inline const char* OUTLINER_ICON_VIEW      = "Eye";
    static constexpr inline const char* OUTLINER_ICON_CAMERA    = "Camera";
    static constexpr inline const char* OUTLINER_ICON_PHYSICS   = "Bone";

    static std::shared_ptr<Chicane::Scene> editorScene()
    {
        return Tool::sInstance().getHomeScene();
    }

    static void restoreEditorControl(const std::shared_ptr<Chicane::Scene>& inScene)
    {
        if (!inScene)
        {
            return;
        }

        if (Chicane::Director* director = inScene->getDirector())
        {
            if (director->isPlaying() || director->isPaused())
            {
                return;
            }
        }

        inScene->runOnOwner(
            [inScene]()
            {
                Tool::sInstance().possess(inScene);
                Tool::sInstance().bindViewTarget(inScene, inScene.get());
            }
        );
    }

    static std::shared_ptr<Chicane::Scene> workspaceScene(bool bInIsAssetsWorkspace)
    {
        if (bInIsAssetsWorkspace)
        {
            return Tool::sInstance().getViewerScene();
        }

        return Tool::sInstance().getHomeScene();
    }

    static Chicane::String outlinerIcon(const Chicane::Object* inObject)
    {
        if (!inObject)
        {
            return OUTLINER_ICON_ACTOR;
        }

        if (dynamic_cast<const Chicane::ACharacter*>(inObject))
        {
            return OUTLINER_ICON_CHARACTER;
        }

        if (dynamic_cast<const Chicane::APawn*>(inObject))
        {
            return OUTLINER_ICON_PAWN;
        }

        if (dynamic_cast<const Chicane::ASky*>(inObject))
        {
            return OUTLINER_ICON_SKY;
        }

        if (dynamic_cast<const Chicane::ACamera*>(inObject))
        {
            return OUTLINER_ICON_CAMERA;
        }

        if (dynamic_cast<const Chicane::ALight*>(inObject))
        {
            return OUTLINER_ICON_LIGHT;
        }

        if (dynamic_cast<const Chicane::ASound*>(inObject))
        {
            return OUTLINER_ICON_SOUND;
        }

        if (dynamic_cast<const Chicane::CMesh*>(inObject))
        {
            return OUTLINER_ICON_MESH;
        }

        if (const Chicane::Component* component = dynamic_cast<const Chicane::Component*>(inObject))
        {
            if (dynamic_cast<const Chicane::Component*>(component->getParent()))
            {
                return "Image";
            }
        }

        if (dynamic_cast<const Chicane::CLight*>(inObject))
        {
            return OUTLINER_ICON_LIGHT;
        }

        if (dynamic_cast<const Chicane::CSound*>(inObject))
        {
            return OUTLINER_ICON_SOUND;
        }

        if (dynamic_cast<const Chicane::CCamera*>(inObject))
        {
            return OUTLINER_ICON_CAMERA;
        }

        if (dynamic_cast<const Chicane::CPhysics*>(inObject))
        {
            return OUTLINER_ICON_PHYSICS;
        }

        if (dynamic_cast<const Chicane::CView*>(inObject))
        {
            return OUTLINER_ICON_VIEW;
        }

        if (dynamic_cast<const Chicane::Component*>(inObject))
        {
            return OUTLINER_ICON_MESH;
        }

        return OUTLINER_ICON_ACTOR;
    }

    static Page::Viewport* findViewportPage(HomeView* inHome)
    {
        return inHome ? Page::findViewport(inHome) : nullptr;
    }

    static void syncViewportPreview(HomeView* inHome, Chicane::Object* inItem)
    {
        if (Page::Viewport* page = findViewportPage(inHome))
        {
            page->syncViewPreview(inItem);
        }
    }

    static bool hasOutlinerChildren(const Chicane::Object* inObject)
    {
        if (!inObject)
        {
            return false;
        }

        for (Chicane::Object* attachment : inObject->getAttachments())
        {
            if (attachment && !attachment->isTransient())
            {
                return true;
            }
        }

        return false;
    }

    HomeView::HomeView(Chicane::Box::Engine* inBox)
        : Chicane::Grid::View(inBox),
          outlinerNodes({}),
          selectedItem(nullptr),
          theme("dark"),
          workspace(WORKSPACE_VIEWPORT),
          bIsViewportWorkspace(true),
          bIsAssetsWorkspace(false),
          viewportTabState(STATE_ACTIVE),
          assetsTabState(STATE_IDLE),
          selectedFolderPath(Chicane::String::sEmpty()),
          selectedAssetName(Chicane::String::sEmpty()),
          maximizeState("restored"),
          menus({}),
          bIsViewPreviewOpen(false),
          orientation("horizontal"),
          translateState(STATE_ACTIVE),
          rotateState(STATE_IDLE),
          scaleState(STATE_IDLE),
          coordinateSpace(CoordinateSpace::Absolute),
          telemetry(nullptr),
          m_activeWorkspace(WORKSPACE_VIEWPORT),
          m_expandedOutlinerItems({}),
          m_editingOutlinerItem(nullptr),
          m_outlinerEditId(Chicane::String::sEmpty()),
          m_bIsOutlinerDirty(false),
          m_watchedHomeScene(nullptr),
          m_watchedViewerScene(nullptr),
          m_homeActorSubscription({}),
          m_homeComponentSubscription({}),
          m_viewerActorSubscription({}),
          m_viewerComponentSubscription({}),
          m_homeActorSignature(0),
          m_homeComponentSignature(0),
          m_viewerActorSignature(0),
          m_viewerComponentSignature(0),
          m_bIsListening(nullptr),
          m_pawnSubscription({})
    {
        addRoute({WORKSPACE_VIEWPORT, "Assets/Editor/UI/Pages/Viewport/Index.grid"});
        addRoute({WORKSPACE_ASSETS, "Assets/Editor/UI/Pages/AssetManager/Index.grid"});
        navigate(WORKSPACE_VIEWPORT);

        import("Assets/Editor/UI/Views/Home/Index.grid", "Assets/Editor/UI/Views/Home/Index.decal");

        initMenus();
        bindHost(this);

        bindController();
    }

    HomeView::~HomeView()
    {
        m_homeActorSubscription.complete();
        m_homeComponentSubscription.complete();
        m_viewerActorSubscription.complete();
        m_viewerComponentSubscription.complete();
        unbindController();
    }

    void HomeView::tick(float inDeltaTime)
    {
        {
            CH_TRACER_SCOPE_SLICE("Editor", "Home", "Outliner");
            watchOutliner();
            flushPendingRebuilds();
        }

        if (Chicane::Window* window = Tool::sInstance().getWindow())
        {
            maximizeState = window->isMaximized() ? "maximized" : "restored";
        }

        if (Chicane::Instance* instance = getInstance())
        {
            telemetry = &instance->getTelemetry();
        }

        syncMenuChecks();
        Chicane::Grid::View::tick(inDeltaTime);
    }

    void HomeView::onTick(float inDeltaTime)
    {
        Chicane::Grid::View::onTick(inDeltaTime);
    }

    template <typename T>
    static std::uint64_t outlinerSignature(const std::vector<T*>& inObjects)
    {
        std::uint64_t hash = 14695981039346656037ull;

        for (T* object : inObjects)
        {
            if (!object || object->isTransient())
            {
                continue;
            }

            hash ^= static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(object));
            hash *= 1099511628211ull;
        }

        return hash;
    }

    void HomeView::watchOutliner()
    {
        const auto watch = [this](
                               const std::shared_ptr<Chicane::Scene>& inScene,
                               Chicane::Scene*&                       outWatched,
                               Chicane::SceneActorsSubscription&      outActors,
                               Chicane::SceneComponentsSubscription&  outComponents,
                               std::uint64_t&                         outActorSignature,
                               std::uint64_t&                         outComponentSignature
                           )
        {
            Chicane::Scene* scene = inScene.get();
            if (scene == outWatched)
            {
                return;
            }

            outActors.complete();
            outComponents.complete();
            outWatched            = scene;
            outActorSignature     = 0;
            outComponentSignature = 0;

            if (!scene)
            {
                return;
            }

            outActors = scene->watchActors(
                [this, &outActorSignature](std::vector<Chicane::Actor*> inActors)
                {
                    const std::uint64_t signature = outlinerSignature(inActors);
                    if (signature == outActorSignature)
                    {
                        return;
                    }

                    outActorSignature = signature;
                    requestOutlinerRebuild();
                }
            );
            outComponents = scene->watchComponents(
                [this, &outComponentSignature](std::vector<Chicane::Component*> inComponents)
                {
                    const std::uint64_t signature = outlinerSignature(inComponents);
                    if (signature == outComponentSignature)
                    {
                        return;
                    }

                    outComponentSignature = signature;
                    requestOutlinerRebuild();
                }
            );
        };

        watch(
            Tool::sInstance().getHomeScene(),
            m_watchedHomeScene,
            m_homeActorSubscription,
            m_homeComponentSubscription,
            m_homeActorSignature,
            m_homeComponentSignature
        );
        watch(
            Tool::sInstance().getViewerScene(),
            m_watchedViewerScene,
            m_viewerActorSubscription,
            m_viewerComponentSubscription,
            m_viewerActorSignature,
            m_viewerComponentSignature
        );
    }

    void HomeView::bindController()
    {
        unbindController();

        Chicane::Controller* controller = Tool::sInstance().getController();
        if (!controller)
        {
            return;
        }

        m_bIsListening                  = std::make_shared<bool>(true);
        std::shared_ptr<bool> listening = m_bIsListening;

        m_pawnSubscription = controller->watchAttachment(
            [this, listening](Chicane::APawn* inPawn)
            {
                if (!listening || !*listening || !dynamic_cast<Character*>(inPawn))
                {
                    return;
                }

                bindInput(Tool::sInstance().getController());
            }
        );
    }

    void HomeView::unbindController()
    {
        if (m_bIsListening)
        {
            *m_bIsListening = false;
        }

        m_pawnSubscription.complete();
    }

    void HomeView::bindInput(Chicane::Controller* inController)
    {
        if (!inController)
        {
            return;
        }

        std::shared_ptr<bool> listening = m_bIsListening;

        inController->bindEvent(
            Chicane::Input::KeyboardButton::Delete,
            Chicane::Input::Status::Pressed,
            [this, listening]()
            {
                if (!listening || !*listening)
                {
                    return;
                }

                Chicane::Window* window = Tool::sInstance().getWindow();
                if (window && window->isTextInputActive())
                {
                    return;
                }

                if (m_editingOutlinerItem)
                {
                    return;
                }

                onItemDelete();
            }
        );
    }

    void HomeView::onAssetImport()
    {
        Chicane::FileSystem::FileDialog dialog;
        dialog.bCanSelectMany = false;
        dialog.location       = "/";
        dialog.title          = "Select mesh";
        dialog.addFilter("Meshes", {Chicane::Box::Mesh::EXTENSION});

        dialog.open(
            [](const Chicane::FileSystem::Item::List& inFiles)
            {
                std::shared_ptr<Chicane::Scene> scene = editorScene();
                if (!scene)
                {
                    return;
                }

                std::shared_ptr<Scene> editor = asEditorScene(scene);
                if (!editor)
                {
                    return;
                }

                for (const Chicane::FileSystem::Item& item : inFiles)
                {
                    if (item.type != Chicane::FileSystem::ItemType::File)
                    {
                        continue;
                    }

                    if (item.extension.equals(Chicane::Box::Mesh::EXTENSION))
                    {
                        editor->spawnMeshActor(item.path);
                    }
                }
            }
        );
    }

    void HomeView::onThemeSwitch(Chicane::String inValue)
    {
        theme = inValue;
    }

    bool HomeView::hasSelectedItem() const
    {
        return selectedItem != nullptr;
    }

    void HomeView::onItemSelection(Chicane::Object* inItem)
    {
        if (m_editingOutlinerItem && m_editingOutlinerItem != inItem)
        {
            commitOutlinerEdit(false);
        }

        syncViewportPreview(this, inItem);

        if (selectedItem == inItem)
        {
            return;
        }

        selectedItem = inItem;

        if (std::shared_ptr<Scene> scene = asEditorScene(workspaceScene(bIsAssetsWorkspace)))
        {
            scene->setSelection(selectedItem);
        }

        const std::size_t expanded = m_expandedOutlinerItems.size();
        expandOutlinerAncestors(selectedItem);
        const bool bSizeDiffers = static_cast<bool>(m_expandedOutlinerItems.size() != expanded);

        if (bSizeDiffers)
        {
            requestOutlinerRebuild();
        }

        if (!bSizeDiffers)
        {
            syncOutlinerSelection();
        }
    }

    void HomeView::onItemToggle(Chicane::Object* inItem)
    {
        if (!inItem || !hasOutlinerChildren(inItem))
        {
            return;
        }

        if (m_expandedOutlinerItems.erase(inItem) == 0)
        {
            m_expandedOutlinerItems.insert(inItem);
        }

        requestOutlinerRebuild();
    }

    void HomeView::onItemEdit()
    {
        if (!selectedItem)
        {
            return;
        }

        if (m_editingOutlinerItem == selectedItem)
        {
            return;
        }

        commitOutlinerEdit(false);

        m_editingOutlinerItem = selectedItem;
        m_outlinerEditId      = selectedItem->getId();

        requestOutlinerRebuild();
    }

    void HomeView::onItemDelete()
    {
        if (!selectedItem || selectedItem->isTransient() || selectedItem->isNative())
        {
            return;
        }

        if (m_editingOutlinerItem)
        {
            commitOutlinerEdit(false);
        }

        std::shared_ptr<Scene> scene = asEditorScene(workspaceScene(bIsAssetsWorkspace));
        if (!scene)
        {
            return;
        }

        Chicane::Object* item = selectedItem;
        onItemSelection(nullptr);
        scene->destroyObject(item);
    }

    void HomeView::onItemIdInput(Chicane::Object* inItem, Chicane::String inValue)
    {
        if (!inItem || inItem != m_editingOutlinerItem)
        {
            return;
        }

        m_outlinerEditId = inValue;

        for (OutlinerNode& node : outlinerNodes)
        {
            if (node.item == inItem)
            {
                node.label = inValue;

                break;
            }
        }
    }

    void HomeView::onItemIdCommit()
    {
        commitOutlinerEdit();
    }

    void HomeView::onWorkspaceViewport()
    {
        setWorkspace(WORKSPACE_VIEWPORT);
    }

    void HomeView::onWorkspaceAssets()
    {
        setWorkspace(WORKSPACE_ASSETS);
    }

    void HomeView::setWorkspace(const Chicane::String& inValue)
    {
        workspace            = inValue;
        bIsViewportWorkspace = workspace.equals(WORKSPACE_VIEWPORT);
        bIsAssetsWorkspace   = workspace.equals(WORKSPACE_ASSETS);
        viewportTabState     = bIsViewportWorkspace ? STATE_ACTIVE : STATE_IDLE;
        assetsTabState       = bIsAssetsWorkspace ? STATE_ACTIVE : STATE_IDLE;
        navigate(inValue);

        if (m_activeWorkspace.equals(inValue))
        {
            return;
        }

        m_activeWorkspace = inValue;

        if (std::shared_ptr<Scene> home = asEditorScene(Tool::sInstance().getHomeScene()))
        {
            home->setSelection(nullptr);
        }

        if (std::shared_ptr<ViewerScene> viewer = Tool::sInstance().getViewerScene())
        {
            viewer->setSelection(nullptr);
        }

        selectedItem = nullptr;
        syncViewportPreview(this, nullptr);

        const bool bAssetsWorkspace = static_cast<bool>(bIsAssetsWorkspace);

        if (bAssetsWorkspace)
        {
            Tool::sInstance().activateViewerScene();
        }

        if (!bAssetsWorkspace)
        {
            Tool::sInstance().activateHomeScene();
        }

        requestOutlinerRebuild();
    }

    void HomeView::onTrackNew()
    {
        if (std::shared_ptr<Chicane::Scene> scene = editorScene())
        {
            scene->runOnOwner(
                [scene]()
                {
                    scene->open({});
                    restoreEditorControl(scene);
                }
            );

            onItemSelection(nullptr);
        }
    }

    void HomeView::onTrackOpen()
    {
        Chicane::FileSystem::FileDialog dialog;
        dialog.bCanSelectMany = false;
        dialog.title          = "Open Track";
        dialog.addFilter("Tracks", {Chicane::Track::EXTENSION});

        dialog.open(
            [this](const Chicane::FileSystem::Item::List& inFiles)
            {
                std::shared_ptr<Chicane::Scene> scene = editorScene();
                if (!scene)
                {
                    return;
                }

                for (const Chicane::FileSystem::Item& item : inFiles)
                {
                    if (item.type != Chicane::FileSystem::ItemType::File)
                    {
                        continue;
                    }

                    const Chicane::FileSystem::Path path = item.path;
                    scene->runOnOwner(
                        [scene, path]()
                        {
                            scene->open(path);
                            restoreEditorControl(scene);
                        }
                    );

                    onItemSelection(nullptr);

                    return;
                }
            }
        );
    }

    void HomeView::onTrackSave()
    {
        std::shared_ptr<Chicane::Scene> scene = editorScene();
        if (!scene)
        {
            return;
        }

        if (scene->getFilepath().isEmpty())
        {
            onTrackSaveAs();

            return;
        }

        scene->save();
    }

    void HomeView::onTrackSaveAs()
    {
        Chicane::FileSystem::FileDialog dialog;
        dialog.bCanSelectMany = false;
        dialog.title          = "Save Track";
        dialog.addFilter("Tracks", {Chicane::Track::EXTENSION});

        dialog.open(
            [](const Chicane::FileSystem::Item::List& inFiles)
            {
                std::shared_ptr<Chicane::Scene> scene = editorScene();
                if (!scene)
                {
                    return;
                }

                for (const Chicane::FileSystem::Item& item : inFiles)
                {
                    Chicane::FileSystem::Path path = item.path;
                    if (!path.extension().toString().equals(Chicane::Track::EXTENSION))
                    {
                        path = path.withExtension(Chicane::Track::EXTENSION);
                    }

                    scene->save(path);
                    scene->setFilepath(path);

                    return;
                }
            }
        );
    }

    void HomeView::onExplorerAssetDrop(Chicane::String inPath)
    {
        if (inPath.isEmpty())
        {
            return;
        }

        std::shared_ptr<Chicane::Scene> scene = editorScene();
        if (!scene)
        {
            return;
        }

        switch (Chicane::Box::getTypeFromExtension(inPath))
        {
        case Chicane::Box::AssetType::Mesh: {
            if (!bIsViewportWorkspace)
            {
                setWorkspace(WORKSPACE_VIEWPORT);
            }

            std::shared_ptr<Scene> editor = asEditorScene(scene);
            if (!editor)
            {
                break;
            }

            Chicane::Actor* actor = editor->spawnMeshActor(inPath);

            onItemSelection(actor);

            break;
        }

        default:
            break;
        }
    }

    void HomeView::rebuildOutliner()
    {
        expandOutlinerAncestors(selectedItem);

        outlinerNodes.clear();

        std::shared_ptr<Chicane::Scene> scene = workspaceScene(bIsAssetsWorkspace);
        if (!scene)
        {
            m_expandedOutlinerItems.clear();
            m_editingOutlinerItem = nullptr;
            m_outlinerEditId      = Chicane::String::sEmpty();

            return;
        }

        std::unordered_set<Chicane::Object*> live;
        for (Chicane::Actor* actor : scene->getActors())
        {
            if (!actor || actor->isTransient())
            {
                continue;
            }

            appendOutlinerNode(actor, 0, true, live);
        }

        for (auto it = m_expandedOutlinerItems.begin(); it != m_expandedOutlinerItems.end();)
        {
            if (live.find(*it) == live.end())
            {
                it = m_expandedOutlinerItems.erase(it);

                continue;
            }

            it++;
        }

        if (selectedItem && live.find(selectedItem) == live.end())
        {
            selectedItem = nullptr;
            syncViewportPreview(this, nullptr);

            if (std::shared_ptr<Scene> editor = asEditorScene(scene))
            {
                editor->setSelection(nullptr);
            }
        }

        if (m_editingOutlinerItem && live.find(m_editingOutlinerItem) == live.end())
        {
            m_editingOutlinerItem = nullptr;
            m_outlinerEditId      = Chicane::String::sEmpty();
        }
    }

    void HomeView::appendOutlinerNode(
        Chicane::Object* inObject, int inDepth, bool bInIsVisible, std::unordered_set<Chicane::Object*>& outLive
    )
    {
        if (!inObject)
        {
            return;
        }

        outLive.insert(inObject);

        const bool bHasChildren = hasOutlinerChildren(inObject);
        const bool bIsExpanded  = m_expandedOutlinerItems.find(inObject) != m_expandedOutlinerItems.end();

        if (bInIsVisible)
        {
            OutlinerNode node;
            node.item             = inObject;
            node.label            = inObject == m_editingOutlinerItem ? m_outlinerEditId : inObject->getId();
            node.icon             = outlinerIcon(inObject);
            node.indent           = Chicane::String::sSprint("%.2fem", static_cast<float>(inDepth) * 0.85f);
            node.expandState      = !bHasChildren ? OUTLINER_EXPAND_LEAF
                                    : bIsExpanded ? OUTLINER_EXPAND_EXPANDED
                                                  : OUTLINER_EXPAND_COLLAPSED;
            node.bHasChildren     = bHasChildren;
            node.bIsLeaf          = !bHasChildren;
            node.bIsEditing       = inObject == m_editingOutlinerItem;
            node.bShouldShowLabel = !node.bIsEditing;
            node.selectedState    = inObject == selectedItem ? OUTLINER_SELECTED : STATE_IDLE;
            outlinerNodes.push_back(node);
        }

        for (Chicane::Object* attachment : inObject->getAttachments())
        {
            if (!attachment || attachment->isTransient())
            {
                continue;
            }

            appendOutlinerNode(attachment, inDepth + 1, bInIsVisible && bIsExpanded, outLive);
        }
    }

    void HomeView::expandOutlinerAncestors(Chicane::Object* inItem)
    {
        Chicane::Object* current = inItem;
        while (current)
        {
            if (hasOutlinerChildren(current))
            {
                m_expandedOutlinerItems.insert(current);
            }

            current = current->getParent();
        }
    }

    void HomeView::syncOutlinerSelection()
    {
        bool bFound = selectedItem == nullptr;
        for (OutlinerNode& node : outlinerNodes)
        {
            const bool            bIsSelected = node.item == selectedItem;
            const Chicane::String next        = bIsSelected ? OUTLINER_SELECTED : STATE_IDLE;
            if (bIsSelected)
            {
                bFound = true;
            }

            if (!node.selectedState.equals(next))
            {
                node.selectedState = next;
            }
        }

        if (selectedItem && !bFound)
        {
            requestOutlinerRebuild();
            return;
        }

        (void)0;
    }

    void HomeView::commitOutlinerEdit(bool bInShouldRebuild)
    {
        Chicane::Object* item = m_editingOutlinerItem;
        if (!item)
        {
            return;
        }

        const Chicane::String id = m_outlinerEditId.trim();
        m_editingOutlinerItem    = nullptr;
        m_outlinerEditId         = Chicane::String::sEmpty();

        if (!id.isEmpty() && !id.equals(item->getId()))
        {
            std::shared_ptr<Chicane::Scene> scene     = workspaceScene(bIsAssetsWorkspace);
            const bool                      bHasScene = static_cast<bool>(scene);

            if (bHasScene)
            {
                Chicane::Object* existing = scene->getObject(id);
                if (!existing || existing == item)
                {
                    item->setId(id);
                }
            }

            if (!bHasScene)
            {
                item->setId(id);
            }
        }

        if (bInShouldRebuild)
        {
            requestOutlinerRebuild();
        }
    }

    void HomeView::requestOutlinerRebuild()
    {
        m_bIsOutlinerDirty.store(true, std::memory_order_release);
    }

    void HomeView::flushPendingRebuilds()
    {
        if (m_bIsOutlinerDirty.exchange(false, std::memory_order_acq_rel))
        {
            rebuildOutliner();
        }
    }

    void HomeView::onMinimize()
    {
        if (Chicane::Window* window = Tool::sInstance().getWindow())
        {
            window->minimize();
        }
    }

    void HomeView::onMaximize()
    {
        if (Chicane::Window* window = Tool::sInstance().getWindow())
        {
            window->maximize();
        }
    }

    void HomeView::onClose()
    {
        if (Chicane::Window* window = Tool::sInstance().getWindow())
        {
            window->close();
        }
    }

    void HomeView::onViewPreviewClose()
    {
        bIsViewPreviewOpen = false;
    }

    void HomeView::applyGizmo(const Chicane::String& inKind)
    {
        std::shared_ptr<Chicane::Scene> world = Tool::sInstance().getActiveWorld();
        Scene*                          scene = dynamic_cast<Scene*>(world.get());
        if (!scene)
        {
            return;
        }

        const bool bIsTranslate = inKind.equals("translate");
        const bool bIsRotate    = !bIsTranslate && inKind.equals("rotate");
        const bool bIsScale     = !bIsTranslate && !bIsRotate && inKind.equals("scale");

        if (bIsTranslate)
        {
            scene->setGizmoType(GizmoType::Translation);
        }

        if (bIsRotate)
        {
            scene->setGizmoType(GizmoType::Rotation);
        }

        if (bIsScale)
        {
            scene->setGizmoType(GizmoType::Scale);
        }

        translateState = bIsTranslate ? STATE_ACTIVE : STATE_IDLE;
        rotateState    = bIsRotate ? STATE_ACTIVE : STATE_IDLE;
        scaleState     = bIsScale ? STATE_ACTIVE : STATE_IDLE;
    }

    void HomeView::onGizmoTranslate()
    {
        applyGizmo("translate");
    }

    void HomeView::onGizmoRotate()
    {
        applyGizmo("rotate");
    }

    void HomeView::onGizmoScale()
    {
        applyGizmo("scale");
    }

    void HomeView::onSpawn(Chicane::String)
    {}

    void HomeView::onViewportHover()
    {
        if (Page::Viewport* page = findViewportPage(this))
        {
            page->onViewportHover();
        }
    }

    void HomeView::onViewportClick()
    {
        if (Page::Viewport* page = findViewportPage(this))
        {
            page->onViewportClick();
        }
    }

    void HomeView::onViewportFocus()
    {
        if (Page::Viewport* page = findViewportPage(this))
        {
            page->onViewportFocus();
        }
    }

    void HomeView::onViewportBlur()
    {
        if (Page::Viewport* page = findViewportPage(this))
        {
            page->onViewportBlur();
        }
    }

    void HomeView::onExplorerFolder(Chicane::String inPath)
    {
        selectedFolderPath = inPath;
        selectedAssetName  = Chicane::String::sEmpty();
    }

    void HomeView::onExplorerAsset(Chicane::String inName)
    {
        selectedAssetName = inName;
    }

    void HomeView::onAttributeCommit(Chicane::String, Chicane::String)
    {}

    void HomeView::initMenus()
    {
        HeaderMenuItem level = {};
        level.label          = "Level";

        HeaderMenuItem create = {};
        create.label          = "New";
        create.shortcut       = "Ctrl+N";
        create.action         = "onTrackNew()";
        level.children.push_back(create);

        HeaderMenuItem open = {};
        open.label          = "Open";
        open.shortcut       = "Ctrl+O";
        open.action         = "onTrackOpen()";
        level.children.push_back(open);

        HeaderMenuItem save = {};
        save.label          = "Save";
        save.shortcut       = "Ctrl+S";
        save.action         = "onTrackSave()";
        level.children.push_back(save);

        HeaderMenuItem saveAs = {};
        saveAs.label          = "Save As";
        saveAs.action         = "onTrackSaveAs()";
        level.children.push_back(saveAs);

        HeaderMenuItem file = {};
        file.label          = "File";
        file.children.push_back(level);
        menus.push_back(file);

        HeaderMenuItem themes = {};
        themes.label          = "Themes";
        for (const Chicane::String& name : {"light", "dark"})
        {
            HeaderMenuItem submenu = {};
            submenu.label          = name.toUpper().substr(0, 1) + name.substr(1);
            submenu.action         = "onThemeSwitch(\"" + name + "\")";
            themes.children.push_back(submenu);
        }

        HeaderMenuItem settings = {};
        settings.label          = "Settings";
        settings.children.push_back(themes);
        menus.push_back(settings);
    }

    void HomeView::syncMenuChecks()
    {
        for (HeaderMenuItem& root : menus)
        {
            for (HeaderMenuItem& group : root.children)
            {
                if (!group.label.equals("Themes"))
                {
                    continue;
                }

                for (HeaderMenuItem& item : group.children)
                {
                    item.bIsChecked = theme.equals(item.label.toLower());
                }
            }
        }
    }

}
