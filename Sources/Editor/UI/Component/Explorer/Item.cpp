#include "Editor/UI/Component/Explorer/Item.reflected.hpp"

#include <Chicane/Box.hpp>
#include <Chicane/Box/Engine.hpp>
#include <Chicane/Box/Asset/Preview.hpp>
#include <Chicane/Box/Asset/Type.hpp>
#include <Chicane/Core/FileSystem/Item.hpp>
#include <Chicane/Core/FileSystem/Item/Type.hpp>
#include <Chicane/Core/Input/Mouse/Button/Event.hpp>
#include <Chicane/Core/Input/Mouse/Motion/Event.hpp>
#include <Chicane/Core/Window/Event/Type.hpp>
#include <Chicane/Grid/Style.hpp>
#include <Chicane/Renderer/Draw.hpp>
#include <Chicane/Runtime/Application.hpp>
#include <Chicane/Runtime/Instance.hpp>

#include "Editor/Tool.hpp"
#include "Editor/UI/Component/Explorer.hpp"

namespace Editor
{
    ExplorerItem::ExplorerItem(const Chicane::XmlNode& inNode)
        : Chicane::Grid::Button(inNode),
          kind(ExplorerItemKind::File),
          typeClass("file"),
          dragClass("static"),
          ghostClass("solid"),
          selectionState("idle"),
          itemName(Chicane::String::sEmpty()),
          itemPath(Chicane::String::sEmpty()),
          m_item(nullptr),
          m_boundIndex(-1),
          m_slot(Chicane::Vec2::sZero()),
          m_pointer(Chicane::Vec2::sZero()),
          m_grab(Chicane::Vec2::sZero()),
          m_ghostSize(Chicane::Vec2::sZero()),
          m_bIsGhost(false)
    {
        load(
            "Assets/Editor/UI/Components/Explorer/Item/Index.grid",
            "Assets/Editor/UI/Components/Explorer/Item/Index.decal"
        );
    }

    bool ExplorerItem::onEvent(const Chicane::WindowEvent& inEvent)
    {
        const bool bTypeMouseMotion = static_cast<bool>(inEvent.type == Chicane::WindowEventType::MouseMotion);

        if (bTypeMouseMotion)
        {
            const Chicane::Input::MouseMotionEvent event =
                *static_cast<Chicane::Input::MouseMotionEvent*>(inEvent.data);
            m_pointer = event.location;

            const bool bGhost = static_cast<bool>(m_bIsGhost);

            if (bGhost)
            {
                moveGhost(m_pointer);
            }

            const bool bTypeMouseButtonDownOrTypeMouseButtonUp = !bGhost && (isDragging());

            if (bTypeMouseButtonDownOrTypeMouseButtonUp)
            {
                if (Explorer* explorer = findExplorer())
                {
                    explorer->updateItemDrag(m_pointer);
                }
            }
        }

        const bool bTypeMouseButtonDownOrTypeMouseButtonUp =
            !bTypeMouseMotion && (inEvent.type == Chicane::WindowEventType::MouseButtonDown ||
                                  inEvent.type == Chicane::WindowEventType::MouseButtonUp);

        if (bTypeMouseButtonDownOrTypeMouseButtonUp)
        {
            const Chicane::Input::MouseButtonEvent event =
                *static_cast<Chicane::Input::MouseButtonEvent*>(inEvent.data);
            m_pointer = event.location;
        }

        return Chicane::Grid::Button::onEvent(inEvent);
    }

    float ExplorerItem::getDepth() const
    {
        if (m_bIsGhost)
        {
            return 10000.0f;
        }

        return Chicane::Grid::Button::getDepth();
    }

    void ExplorerItem::onRefresh()
    {
        setEscapesOverflow(m_bIsGhost);
    }

    void ExplorerItem::bind(
        const Chicane::FileSystem::Item* inItem, int inIndex, const Chicane::Vec2& inSlot, bool bInShouldRestyle
    )
    {
        if (m_bIsGhost || ghostClass.equals(Chicane::Grid::Style::DISPLAY_TYPE_HIDDEN))
        {
            return;
        }

        const Chicane::String nextPath = inItem ? inItem->path.lexicallyNormal().toString() : Chicane::String::sEmpty();

        if (!bInShouldRestyle && itemPath.equals(nextPath) && m_boundIndex == inIndex && m_slot.x == inSlot.x &&
            m_slot.y == inSlot.y)
        {
            return;
        }

        const ExplorerItemKind previousKind = kind;
        const Chicane::String  previousType = typeClass;

        m_item       = nullptr;
        m_boundIndex = inIndex;
        m_slot       = inSlot;
        ghostClass   = "solid";
        itemName     = inItem ? inItem->name : Chicane::String::sEmpty();
        itemPath     = nextPath;
        kind         = (inItem && inItem->type == Chicane::FileSystem::ItemType::Folder) ? ExplorerItemKind::Folder
                                                                                         : ExplorerItemKind::File;
        style.display.setRaw(Chicane::Grid::Style::DISPLAY_TYPE_FLEX);

        refreshState();
        refreshPosition();
        markPaintDirty();
        setCulled(false);

        const bool bHasShouldRestyleOrPreviousKindDiffers =
            static_cast<bool>(bInShouldRestyle || previousKind != kind || !previousType.equals(typeClass));

        if (bHasShouldRestyleOrPreviousKindDiffers)
        {
            markStyleDirtySubtree();
            markLayoutDirty();
        }

        if (!bHasShouldRestyleOrPreviousKindDiffers)
        {
            markLayoutDirty();
        }
    }

    void ExplorerItem::unbind()
    {
        if (m_bIsGhost || ghostClass.equals(Chicane::Grid::Style::DISPLAY_TYPE_HIDDEN))
        {
            return;
        }

        m_item       = nullptr;
        m_boundIndex = -1;
        m_slot       = Chicane::Vec2::sZero();
        itemName     = Chicane::String::sEmpty();
        itemPath     = Chicane::String::sEmpty();
        kind         = ExplorerItemKind::File;
        style.display.setRaw(Chicane::Grid::Style::DISPLAY_TYPE_NONE);

        refreshState();
    }

    int ExplorerItem::boundIndex() const
    {
        return m_boundIndex;
    }

    void ExplorerItem::showGhost(
        const ExplorerItem& inSource, Chicane::FileSystem::Item& ioStorage, const Chicane::Vec2& inPointer
    )
    {
        ioStorage      = {};
        ioStorage.name = inSource.itemName;
        ioStorage.type = inSource.kind == ExplorerItemKind::Folder ? Chicane::FileSystem::ItemType::Folder
                                                                   : Chicane::FileSystem::ItemType::File;

        if (!inSource.itemPath.isEmpty())
        {
            ioStorage.path = Chicane::FileSystem::Path(inSource.itemPath);
            if (ioStorage.type == Chicane::FileSystem::ItemType::File)
            {
                ioStorage.extension = ioStorage.path.extension().toString();
            }
        }

        m_bIsGhost = true;
        setEscapesOverflow(true);
        m_item       = &ioStorage;
        m_boundIndex = -2;
        m_slot       = Chicane::Vec2::sZero();
        m_pointer    = inPointer;
        m_grab       = inPointer - inSource.getPosition();
        m_ghostSize  = inSource.getSize();
        ghostClass   = "ghost";

        applyGhostShown();
        refreshState();
        restyleChildren();
        moveGhost(inPointer);
        markPaintDirty();
        setCulled(false);
        markLayoutDirty();
    }

    void ExplorerItem::moveGhost(const Chicane::Vec2& inPointer)
    {
        if (!m_bIsGhost)
        {
            return;
        }

        m_pointer = inPointer;
        setPosition(m_pointer.x - m_grab.x, m_pointer.y - m_grab.y);
        addCursor(style.insetLeft(), style.insetTop());
        markPaintDirty();
        markLayoutDirty();
    }

    void ExplorerItem::hideGhost()
    {
        const bool bNeedsRestyle = m_bIsGhost || ghostClass.equals("ghost");

        m_bIsGhost = false;
        setEscapesOverflow(false);
        m_item       = nullptr;
        m_boundIndex = -1;
        m_grab       = Chicane::Vec2::sZero();
        m_ghostSize  = Chicane::Vec2::sZero();
        ghostClass   = Chicane::Grid::Style::DISPLAY_TYPE_HIDDEN;

        applyGhostHidden();

        if (!bNeedsRestyle)
        {
            return;
        }

        refreshState();
        restyleChildren();
        markPaintDirty();
        markLayoutDirty();
    }

    bool ExplorerItem::isGhost() const
    {
        return m_bIsGhost;
    }

    void ExplorerItem::applyGhostShown()
    {
        if (m_ghostSize.x > 0.0f && m_ghostSize.y > 0.0f)
        {
            setSize(m_ghostSize);
        }

        style.display.set(Chicane::Grid::StyleDisplay::Flex);
        style.display.setRaw(Chicane::Grid::Style::DISPLAY_TYPE_FLEX);
        style.position.set(Chicane::Grid::StylePosition::Absolute);
        style.position.setRaw(Chicane::Grid::Style::POSITION_TYPE_ABSOLUTE);
        style.opacity.set(0.55f);
        style.zIndex.set(999.0f);
    }

    void ExplorerItem::applyGhostHidden()
    {
        style.display.set(Chicane::Grid::StyleDisplay::None);
        style.display.setRaw(Chicane::Grid::Style::DISPLAY_TYPE_NONE);
        style.opacity.set(1.0f);
        style.zIndex.set(0.0f);
    }

    void ExplorerItem::restyleChildren()
    {
        for (Chicane::Grid::Component* child : getChildren())
        {
            if (child)
            {
                child->markStyleDirtySubtree();
            }
        }
    }

    void ExplorerItem::onTick(float inDeltaTime)
    {
        Chicane::Grid::Button::onTick(inDeltaTime);

        if (m_bIsGhost)
        {
            const ExplorerItemKind previousKind = kind;
            refreshState();
            if (previousKind != kind)
            {
                restyleChildren();
            }

            applyGhostShown();

            return;
        }

        if (ghostClass.equals(Chicane::Grid::Style::DISPLAY_TYPE_HIDDEN))
        {
            applyGhostHidden();

            return;
        }

        if (m_boundIndex < 0)
        {
            return;
        }

        const ExplorerItemKind previousKind = kind;
        const Chicane::String  previous     = selectionState;
        refreshState();

        if (previousKind != kind || !previous.equals(selectionState))
        {
            markStyleDirtySubtree();
        }
    }

    void ExplorerItem::onDrag()
    {
        if (m_bIsGhost || !isDroppableAsset())
        {
            return;
        }

        if (Explorer* explorer = findExplorer())
        {
            explorer->beginItemDrag(this, m_pointer);
        }
    }

    void ExplorerItem::onDragEnd()
    {
        if (m_bIsGhost)
        {
            return;
        }

        Explorer* explorer = findExplorer();
        if (explorer)
        {
            explorer->endItemDrag();
        }

        if (!isDroppableAsset() || itemPath.isEmpty())
        {
            return;
        }

        if (!explorer)
        {
            return;
        }

        explorer->onDropAssetAt(itemPath, m_pointer);
    }

    void ExplorerItem::refreshPosition()
    {
        if (m_bIsGhost)
        {
            moveGhost(m_pointer);

            return;
        }

        if (m_boundIndex < 0 || !hasParent())
        {
            return;
        }

        style.position.setRaw(Chicane::Grid::Style::POSITION_TYPE_ABSOLUTE);

        const Chicane::Grid::Component* parent      = getParent();
        const Chicane::Grid::Style&     parentStyle = parent->getStyle();
        setPosition(
            parent->getPosition().x + parentStyle.insetLeft() + m_slot.x,
            parent->getPosition().y + parentStyle.insetTop() + m_slot.y
        );
        addCursor(style.insetLeft(), style.insetTop());
    }

    void ExplorerItem::refreshState()
    {
        selectionState = "idle";

        if (m_item)
        {
            if (!itemName.equals(m_item->name))
            {
                itemName = m_item->name;
            }

            const Chicane::String nextPath = m_item->path.lexicallyNormal().toString();
            if (!itemPath.equals(nextPath))
            {
                itemPath = nextPath;
            }

            const ExplorerItemKind nextKind = m_item->type == Chicane::FileSystem::ItemType::Folder
                                                  ? ExplorerItemKind::Folder
                                                  : ExplorerItemKind::File;
            if (kind != nextKind)
            {
                kind = nextKind;
            }
        }

        typeClass = "file";

        const bool bKindFolder = static_cast<bool>(kind == ExplorerItemKind::Folder);

        if (bKindFolder)
        {
            typeClass = "folder";
        }

        const bool bItemPathEmpty = !bKindFolder && (!itemPath.isEmpty());

        if (bItemPathEmpty)
        {
            const Chicane::FileSystem::Path filePath(itemPath);
            const Chicane::Box::AssetType   assetType = Chicane::Box::getTypeFromExtension(filePath);
            if (assetType != Chicane::Box::AssetType::Undefined)
            {
                typeClass = Chicane::toString(assetType).toLower();
            }

            kind = ExplorerItemKind::File;

            if (Chicane::Box::isFileAsset(filePath))
            {
                if (Chicane::Box::Engine* box = getBox())
                {
                    box->requestPreview(filePath);

                    if (const Chicane::Box::AssetPreview* preview = box->findPreview(filePath))
                    {
                        Chicane::Instance& instance = Tool::sInstance().getInstance();
                        if (instance.hasRenderer() && instance.getRenderer()->findTexture(preview->textureId()) >
                                                          Chicane::Renderer::Draw::InvalidId)
                        {
                            kind = ExplorerItemKind::Preview;
                        }
                    }
                }
            }
        }

        dragClass = isDroppableAsset() ? "draggable" : "static";

        if (m_bIsGhost)
        {
            return;
        }

        const Chicane::String selected = parseText("{{ selectedAssetName }}");
        if (!selected.isEmpty() && selected.equals(itemName))
        {
            selectionState = "selected";
        }
    }

    bool ExplorerItem::isDroppableAsset() const
    {
        if (itemPath.isEmpty())
        {
            return false;
        }

        return Chicane::Box::getTypeFromExtension(Chicane::FileSystem::Path(itemPath)) !=
               Chicane::Box::AssetType::Undefined;
    }

    Explorer* ExplorerItem::findExplorer() const
    {
        for (Chicane::Grid::Component* node = getParent(); node != nullptr; node = node->getParent())
        {
            if (Explorer* explorer = dynamic_cast<Explorer*>(node))
            {
                return explorer;
            }

            if (node->isRoot())
            {
                break;
            }
        }

        return nullptr;
    }
}
