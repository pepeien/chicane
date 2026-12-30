#include "Editor/UI/Component/Explorer.reflected.hpp"

#include <algorithm>
#include <cmath>

#include <Chicane/Box/Asset/Type.hpp>
#include <Chicane/Box/Font.hpp>
#include <Chicane/Core/FileSystem/Item/Type.hpp>
#include <Chicane/Core/Input/Mouse/Button/Event.hpp>
#include <Chicane/Core/Input/Mouse/Motion/Event.hpp>
#include <Chicane/Core/Input/Mouse/Wheel/Event.hpp>
#include <Chicane/Core/Tracer.hpp>
#include <Chicane/Core/Window/Event/Type.hpp>
#include <Chicane/Grid/Component.hpp>
#include <Chicane/Grid/Component/Scrollable.hpp>
#include <Chicane/Grid/Component/Viewport.hpp>
#include <Chicane/Grid/Style/Display.hpp>
#include <Chicane/Runtime/Instance.hpp>

#include "Editor/Tool.hpp"
#include "Editor/UI/Component/Dock/Header.hpp"
#include "Editor/UI/Component/Explorer/Item.hpp"
#include "Editor/UI/Component/Explorer/Item/Kind.hpp"
#include "Editor/UI/Prop.hpp"

namespace Editor
{
    static constexpr float ICON_SIZE_MIN_EM = 4.5f;
    static constexpr float ICON_SIZE_MAX_EM = 10.5f;

    static constexpr float TREE_INDENT_EM = 0.85f;

    static constexpr float GRID_GAP_EM        = 0.55f;
    static constexpr float LIST_GAP_EM        = 0.2f;
    static constexpr float LIST_ICON_SCALE    = 0.37f;
    static constexpr float LIST_ROW_PAD_EM    = 0.3f;
    static constexpr int   TILE_OVERSCAN_ROWS = 2;

    static constexpr inline const char* EXPLORER_MAIN_ID = "explorerMain";
    static constexpr inline const char* EXPLORER_TREE_ID = "explorerTree";
    static constexpr inline const char* GRID_CONTENT_ID  = "explorerGridContent";

    static constexpr inline const char* LAYOUT_HORIZONTAL = "horizontal";
    static constexpr inline const char* LAYOUT_VERTICAL   = "vertical";

    static constexpr inline const char* SORT_MATCH = "match";
    static constexpr inline const char* SORT_NAME  = "name";

    static constexpr inline const char* STATE_ACTIVE = "active";
    static constexpr inline const char* STATE_IDLE   = "idle";

    static constexpr inline const char* EXPAND_LEAF      = "leaf";
    static constexpr inline const char* EXPAND_COLLAPSED = "collapsed";
    static constexpr inline const char* EXPAND_EXPANDED  = "expanded";

    static constexpr inline const char* SELECTED = "selected";

    static constexpr inline const char* ICON_DEFAULT_SIZE            = "7em";
    static constexpr inline const float ICON_DEFAULT_SIZE_PERCENTAGE = 40.0f;
    static constexpr inline const float ICON_DEFAULT_SIZE_FACTOR     = 0.25f;
    static constexpr inline const float DRAG_GHOST_THRESHOLD_PX      = 6.0f;

    Explorer::Explorer(const Chicane::XmlNode& inNode)
        : Chicane::Grid::Container(inNode),
          explorerFolder({}),
          gridItems({}),
          treeEntries({}),
          searchQuery(Chicane::String::sEmpty()),
          bIsSearchEmpty(true),
          filterLabel("All Resources"),
          layout(LAYOUT_HORIZONTAL),
          layoutHorizontalState(STATE_ACTIVE),
          layoutVerticalState(STATE_IDLE),
          sortBy(SORT_MATCH),
          sortMatchState(STATE_ACTIVE),
          sortNameState(STATE_IDLE),
          iconSize(ICON_DEFAULT_SIZE),
          iconSizePercent(ICON_DEFAULT_SIZE_PERCENTAGE),
          selectedFolderPath(Chicane::String::sEmpty()),
          selectedAssetName(Chicane::String::sEmpty()),
          orientation(Chicane::String::sEmpty()),
          m_rootFolder({}),
          m_expandedPaths({}),
          m_listedPaths({}),
          m_filter(ExplorerFilter::All),
          m_iconSizeFactor(ICON_DEFAULT_SIZE_FACTOR),
          m_pointer(Chicane::Vec2::sZero()),
          m_tiles({}),
          m_gridContent(nullptr),
          m_gridLayout(Chicane::String::sEmpty()),
          m_gridIconEm(-1.0f),
          m_gridView(Chicane::Vec2::sZero()),
          m_gridScrollY(-1.0f),
          m_gridCount(0),
          m_gridSignature(0),
          m_dragGhost(nullptr),
          m_dragSource(nullptr),
          m_dragItem({}),
          m_dragOrigin(Chicane::Vec2::sZero()),
          m_bIsDragArmed(false),
          m_bIsDragGhostVisible(false)
    {
        Prop::bind(this, ORIENTATION_ATTRIBUTE, orientation);
    }

    void Explorer::onLoad()
    {
        Chicane::XmlNode tile = m_tileDocument.appendChild(ExplorerItem::TAG_ID);

        tile.setAttribute("class", "--{{ layout }}");
        tile.setAttribute("onClick", "{{ onActivateItem(itemName) }}");

        m_rootFolder = Chicane::FileSystem::Item(Chicane::FileSystem::ItemType::Folder, ".");

        ensureListed(m_rootFolder);

        explorerFolder = m_rootFolder;

        setIconSizeFactor(m_iconSizeFactor);
        pumpListings();
        rebuildTree();
        refreshGrid();
        refreshToggleStates();
    }

    bool Explorer::onEvent(const Chicane::WindowEvent& inEvent)
    {
        if (inEvent.type == Chicane::WindowEventType::MouseButtonDown)
        {
            const Chicane::Input::MouseButtonEvent event =
                *static_cast<Chicane::Input::MouseButtonEvent*>(inEvent.data);

            if (event.button != Chicane::Input::MouseButton::Left)
            {
                return Chicane::Grid::Container::onEvent(inEvent);
            }

            if (event.clicks >= 2)
            {
                for (Chicane::Grid::Component* node = getHitAt(event.location); node != nullptr && node != this;
                     node                           = node->getParent())
                {
                    if (!node->getTag().equals(ExplorerItem::TAG_ID))
                    {
                        continue;
                    }

                    ExplorerItem* tile = static_cast<ExplorerItem*>(node);

                    if (tile->kind != ExplorerItemKind::Folder || tile->itemPath.isEmpty())
                    {
                        continue;
                    }

                    expandAncestors(tile->itemPath);
                    m_expandedPaths.insert(sToPathKey(explorerFolder.path).toStandard());
                    onSelectFolder(tile->itemPath);

                    return true;
                }
            }

            return Chicane::Grid::Container::onEvent(inEvent);
        }

        if (inEvent.type == Chicane::WindowEventType::MouseMotion)
        {
            const Chicane::Input::MouseMotionEvent event =
                *static_cast<Chicane::Input::MouseMotionEvent*>(inEvent.data);
            m_pointer = event.location;

            updateItemDrag(m_pointer);

            return Chicane::Grid::Container::onEvent(inEvent);
        }

        if (inEvent.type == Chicane::WindowEventType::MouseWheel)
        {
            return handleWheel(inEvent);
        }

        return Chicane::Grid::Container::onEvent(inEvent);
    }

    void Explorer::tick(float inDeltaTime)
    {
        {
            CH_TRACER_SCOPE_SLICE("Editor", "Explorer", "Tick");

            Chicane::Grid::Container::tick(inDeltaTime);
        }

        {
            CH_TRACER_SCOPE_SLICE("Editor", "Explorer", "Tiles");

            syncGridTiles();
        }
    }

    void Explorer::onTick(float inDeltaTime)
    {
        Chicane::Grid::Container::onTick(inDeltaTime);

        Prop::copy(this, ORIENTATION_ATTRIBUTE, orientation);

        bIsSearchEmpty = searchQuery.isEmpty();

        ensureListed(m_rootFolder);
        pumpListings();
    }

    void Explorer::onSearch()
    {
        bIsSearchEmpty = searchQuery.isEmpty();

        refreshGrid();
    }

    void Explorer::onToggleFilter()
    {
        switch (m_filter)
        {
        case ExplorerFilter::All:
            m_filter = ExplorerFilter::Folders;

            break;
        case ExplorerFilter::Folders:
            m_filter = ExplorerFilter::Files;

            break;
        default:
            m_filter = ExplorerFilter::All;

            break;
        }

        refreshFilterLabel();
        refreshGrid();
    }

    void Explorer::onLayoutHorizontal()
    {
        layout = LAYOUT_HORIZONTAL;

        refreshToggleStates();
    }

    void Explorer::onLayoutVertical()
    {
        layout = LAYOUT_VERTICAL;

        refreshToggleStates();
    }

    void Explorer::onSortMatch()
    {
        sortBy = SORT_MATCH;

        refreshToggleStates();
        refreshGrid();
    }

    void Explorer::onSortName()
    {
        sortBy = SORT_NAME;

        refreshToggleStates();
        refreshGrid();
    }

    void Explorer::onIconSize()
    {
        setIconSizeFactor(iconSizePercent / 100.0f);
    }

    void Explorer::onSelectFolder(Chicane::String inPath)
    {
        if (inPath.isEmpty())
        {
            return;
        }

        inPath = sToPathKey(Chicane::FileSystem::Path(inPath));

        Chicane::FileSystem::Item* found = findFolder(m_rootFolder, inPath);

        if (!found)
        {
            return;
        }

        ensureListed(*found);

        explorerFolder     = *found;
        selectedFolderPath = sToPathKey(found->path);
        selectedAssetName  = Chicane::String::sEmpty();

        const std::string key = inPath.toStandard();

        if (m_expandedPaths.erase(key) == 0)
        {
            m_expandedPaths.insert(key);
        }

        rebuildTree();
        refreshGrid();

        Prop::invoke(this, ON_FOLDER_ATTRIBUTE, selectedFolderPath);
    }

    void Explorer::onActivateItem(Chicane::String inName)
    {
        selectedAssetName = inName;

        Prop::invoke(this, ON_ASSET_ATTRIBUTE, selectedAssetName);
    }

    void Explorer::onDropAssetAt(const Chicane::String& inPath, const Chicane::Vec2& inLocation)
    {
        if (inPath.isEmpty())
        {
            return;
        }

        if (Chicane::Box::getTypeFromExtension(inPath) == Chicane::Box::AssetType::Undefined)
        {
            return;
        }

        if (!isOverViewport(inLocation))
        {
            return;
        }

        Prop::invoke(this, ON_ASSET_DROP_ATTRIBUTE, inPath);
    }

    void Explorer::beginItemDrag(ExplorerItem* inSource, const Chicane::Vec2& inPointer)
    {
        if (!inSource || inSource->isGhost())
        {
            return;
        }

        m_dragSource          = inSource;
        m_dragOrigin          = inPointer;
        m_pointer             = inPointer;
        m_bIsDragArmed        = true;
        m_bIsDragGhostVisible = false;
    }

    void Explorer::updateItemDrag(const Chicane::Vec2& inPointer)
    {
        if (!m_bIsDragArmed || !m_dragSource)
        {
            return;
        }

        m_pointer = inPointer;

        if (!m_bIsDragGhostVisible)
        {
            const float dx = inPointer.x - m_dragOrigin.x;
            const float dy = inPointer.y - m_dragOrigin.y;

            if ((dx * dx) + (dy * dy) < (DRAG_GHOST_THRESHOLD_PX * DRAG_GHOST_THRESHOLD_PX))
            {
                return;
            }

            showDragGhost(m_dragSource, inPointer);

            return;
        }

        if (m_dragGhost)
        {
            m_dragGhost->moveGhost(inPointer);
        }
    }

    void Explorer::endItemDrag()
    {
        hideDragGhost();

        m_dragSource          = nullptr;
        m_bIsDragArmed        = false;
        m_bIsDragGhostVisible = false;
        m_dragOrigin          = Chicane::Vec2::sZero();
    }

    void Explorer::ensureDragGhost()
    {
        if (m_dragGhost)
        {
            return;
        }

        if (m_tileDocument.empty())
        {
            return;
        }

        m_dragGhost = dynamic_cast<ExplorerItem*>(Chicane::Grid::Component::sCreate(m_tileDocument.getFirstChild()));

        if (!m_dragGhost)
        {
            return;
        }

        m_dragGhost->hideGhost();
        addChild(m_dragGhost);
    }

    void Explorer::showDragGhost(ExplorerItem* inSource, const Chicane::Vec2& inPointer)
    {
        if (!inSource)
        {
            return;
        }

        ensureDragGhost();

        if (!m_dragGhost)
        {
            return;
        }

        m_dragGhost->showGhost(*inSource, m_dragItem, inPointer);

        m_bIsDragGhostVisible = true;
    }

    void Explorer::hideDragGhost()
    {
        if (m_dragGhost)
        {
            m_dragGhost->hideGhost();
        }

        m_bIsDragGhostVisible = false;
        m_dragItem            = {};
    }

    bool Explorer::sIsListedFolder(const Chicane::FileSystem::Item& inItem)
    {
        return inItem.type == Chicane::FileSystem::ItemType::Folder && sIsListedItem(inItem);
    }

    bool Explorer::sIsListedItem(const Chicane::FileSystem::Item& inItem)
    {
        if (inItem.name.isEmpty() || inItem.name.equals(".", ".."))
        {
            return false;
        }

        return !inItem.name.startsWith('.');
    }

    Chicane::String Explorer::sToPathKey(const Chicane::FileSystem::Path& inPath)
    {
        return inPath.lexicallyNormal().toString();
    }

    bool Explorer::sHasChildFolders(const Chicane::FileSystem::Item& inItem)
    {
        for (const Chicane::FileSystem::Item& child : inItem.children)
        {
            if (sIsListedFolder(child))
            {
                return true;
            }
        }

        return false;
    }

    void Explorer::rebuildTree()
    {
        treeEntries.clear();
        ensureListed(m_rootFolder);
        appendTreeFolders(m_rootFolder.children, 0);
    }

    void Explorer::appendTreeFolders(Chicane::FileSystem::Item::List& inItems, int inDepth)
    {
        std::vector<std::size_t> folders;

        folders.reserve(inItems.size());

        for (std::size_t i = 0; i < inItems.size(); i++)
        {
            if (sIsListedFolder(inItems.at(i)))
            {
                folders.push_back(i);
            }
        }

        std::sort(
            folders.begin(),
            folders.end(),
            [&](std::size_t inA, std::size_t inB)
            { return inItems.at(inA).name.toLower() < inItems.at(inB).name.toLower(); }
        );

        for (const std::size_t index : folders)
        {
            Chicane::FileSystem::Item& folder = inItems.at(index);

            ensureListed(folder);

            ExplorerTreeEntry entry;
            entry.name          = folder.name;
            entry.path          = sToPathKey(folder.path);
            entry.indent        = Chicane::String::sSprint("%fem", static_cast<float>(inDepth) * TREE_INDENT_EM);
            entry.selectedState = entry.path.equals(selectedFolderPath) ? SELECTED : STATE_IDLE;

            const bool bHasChildren = sHasChildFolders(folder);
            const bool bIsExpanded  = m_expandedPaths.find(entry.path.toStandard()) != m_expandedPaths.end();

            const bool bNotChildren = static_cast<bool>(!bHasChildren);

            if (bNotChildren)
            {
                entry.expandState = EXPAND_LEAF;
            }

            if (!bNotChildren)
            {
                entry.expandState = bIsExpanded ? EXPAND_EXPANDED : EXPAND_COLLAPSED;
            }

            treeEntries.push_back(entry);

            if (bHasChildren && bIsExpanded)
            {
                appendTreeFolders(folder.children, inDepth + 1);
            }
        }
    }

    void Explorer::refreshGrid()
    {
        gridItems.clear();

        const Chicane::String query = searchQuery.toLower().trim();

        for (const Chicane::FileSystem::Item& child : explorerFolder.children)
        {
            if (!sIsListedItem(child))
            {
                continue;
            }

            if (m_filter == ExplorerFilter::Folders && child.type != Chicane::FileSystem::ItemType::Folder)
            {
                continue;
            }

            if (m_filter == ExplorerFilter::Files && child.type != Chicane::FileSystem::ItemType::File)
            {
                continue;
            }

            if (!query.isEmpty() && !child.name.toLower().contains(query))
            {
                continue;
            }

            Chicane::FileSystem::Item entry = child;

            entry.children.clear();
            gridItems.push_back(entry);
        }

        std::sort(
            gridItems.begin(),
            gridItems.end(),
            [&](const Chicane::FileSystem::Item& inA, const Chicane::FileSystem::Item& inB)
            {
                if (sortBy.equals(SORT_MATCH) && inA.type != inB.type)
                {
                    return inA.type == Chicane::FileSystem::ItemType::Folder;
                }

                return inA.name.toLower() < inB.name.toLower();
            }
        );
    }

    void Explorer::refreshToggleStates()
    {
        const bool bIsHorizontal = layout.equals(LAYOUT_HORIZONTAL);

        layoutHorizontalState = bIsHorizontal ? STATE_ACTIVE : STATE_IDLE;
        layoutVerticalState   = bIsHorizontal ? STATE_IDLE : STATE_ACTIVE;

        const bool bIsMatch = sortBy.equals(SORT_MATCH);

        sortMatchState = bIsMatch ? STATE_ACTIVE : STATE_IDLE;
        sortNameState  = bIsMatch ? STATE_IDLE : STATE_ACTIVE;
    }

    void Explorer::refreshFilterLabel()
    {
        switch (m_filter)
        {
        case ExplorerFilter::Folders:
            filterLabel = "Folder Resource";

            break;

        case ExplorerFilter::Files:
            filterLabel = "File Resource";

            break;

        default:
            filterLabel = "All Resources";

            break;
        }
    }

    void Explorer::setIconSizeFactor(float inFactor)
    {
        m_iconSizeFactor = std::clamp(inFactor, 0.0f, 1.0f);
        iconSizePercent  = m_iconSizeFactor * 100.0f;
        iconSize         = Chicane::String::sSprint(
            "%.2fem",
            ICON_SIZE_MIN_EM + m_iconSizeFactor * (ICON_SIZE_MAX_EM - ICON_SIZE_MIN_EM)
        );
    }

    Chicane::Grid::Scrollable* Explorer::findScrollableAt(const Chicane::Vec2& inLocation) const
    {
        Chicane::Grid::Scrollable* main = nullptr;
        Chicane::Grid::Scrollable* tree = nullptr;
        Chicane::Grid::Scrollable* grid = nullptr;

        for (Chicane::Grid::Component* child : getChildrenFlat())
        {
            if (!child)
            {
                continue;
            }

            if (child->getId().equals(EXPLORER_MAIN_ID))
            {
                main = dynamic_cast<Chicane::Grid::Scrollable*>(child);

                continue;
            }

            if (child->getId().equals(EXPLORER_TREE_ID))
            {
                tree = dynamic_cast<Chicane::Grid::Scrollable*>(child);

                continue;
            }

            if (child->getId().equals(GRID_CONTENT_ID))
            {
                grid = dynamic_cast<Chicane::Grid::Scrollable*>(child);

                continue;
            }
        }

        if (grid && grid->containsPoint(inLocation))
        {
            return grid;
        }

        if (main && main->containsPoint(inLocation))
        {
            return main;
        }

        if (tree && tree->containsPoint(inLocation))
        {
            return tree;
        }

        return nullptr;
    }

    bool Explorer::handleWheel(const Chicane::WindowEvent& inEvent)
    {
        const Chicane::Input::MouseWheelEvent event = *static_cast<Chicane::Input::MouseWheelEvent*>(inEvent.data);

        Chicane::Vec2 location = event.location;

        if (location.x == 0.0f && location.y == 0.0f)
        {
            location = m_pointer;
        }

        Chicane::Grid::Scrollable* target = findScrollableAt(location);

        if (!target)
        {
            return false;
        }

        const float step = std::max(16.0f, getStyle().font.size.get() * 3.0f);

        target->addScroll(-event.delta.x * step, -event.delta.y * step);

        return true;
    }

    bool Explorer::isOverViewport(const Chicane::Vec2& inLocation) const
    {
        const Chicane::Bounds2D viewport = Tool::sInstance().getViewportRect();

        if (viewport.isEmpty() || !viewport.contains(inLocation))
        {
            return false;
        }

        std::shared_ptr<Chicane::Grid::View> view = Tool::sInstance().getView();

        if (!view)
        {
            return true;
        }

        Chicane::Grid::Component* hit = view->getHitAt(inLocation);

        if (!hit)
        {
            return true;
        }

        for (Chicane::Grid::Component* node = hit; node != nullptr; node = node->getParent())
        {
            if (node->getTag().equals(Chicane::Grid::Viewport::TAG_ID))
            {
                return true;
            }

            if (node->isRoot())
            {
                break;
            }
        }

        return false;
    }

    void Explorer::syncGridTiles()
    {
        Chicane::Grid::Component* content = findGridContent();

        if (!content)
        {
            return;
        }

        Chicane::Grid::Scrollable* scrollable = dynamic_cast<Chicane::Grid::Scrollable*>(content);
        const std::size_t          count      = gridItems.size();
        const Chicane::Vec2        innerNow   = content->getInnerLayoutSize();
        const float                scrollNow  = scrollable ? scrollable->getScroll().y : 0.0f;
        const float   iconEmNow = ICON_SIZE_MIN_EM + m_iconSizeFactor * (ICON_SIZE_MAX_EM - ICON_SIZE_MIN_EM);
        std::uint64_t signature = 14695981039346656037ull;

        for (const Chicane::FileSystem::Item& item : gridItems)
        {
            const std::string path = item.path.lexicallyNormal().toString().toStandard();

            for (unsigned char ch : path)
            {
                signature ^= static_cast<std::uint64_t>(ch);
                signature *= 1099511628211ull;
            }
        }

        if (count == m_gridCount && signature == m_gridSignature && layout.equals(m_gridLayout) &&
            std::abs(scrollNow - m_gridScrollY) < 0.01f && std::abs(innerNow.x - m_gridView.x) < 0.01f &&
            std::abs(innerNow.y - m_gridView.y) < 0.01f && std::abs(iconEmNow - m_gridIconEm) < 0.001f &&
            (count == 0 || m_tiles.size() > 0))
        {
            return;
        }

        m_gridSignature = signature;

        m_gridCount   = count;
        m_gridView    = innerNow;
        m_gridScrollY = scrollNow;

        if (count == 0)
        {
            while (!m_tiles.empty())
            {
                ExplorerItem* extra = m_tiles.back();

                m_tiles.pop_back();
                content->removeChild(extra);
            }

            if (scrollable)
            {
                scrollable->clearVirtualContentSize();
            }

            return;
        }

        const Chicane::Grid::Style& style = content->getStyle();
        const Chicane::Vec2         inner = content->getInnerLayoutSize();

        const bool          bIsVertical       = layout.equals(LAYOUT_VERTICAL);
        const bool          bHasLayoutChanged = !layout.equals(m_gridLayout);
        const Chicane::Vec2 view(std::max(0.0f, inner.x), std::max(0.0f, inner.y));
        const float         em = style.font.size.get() > 0.0f ? style.font.size.get() : Chicane::Box::Font::BASE_SIZE;
        const float         iconEm     = ICON_SIZE_MIN_EM + m_iconSizeFactor * (ICON_SIZE_MAX_EM - ICON_SIZE_MIN_EM);
        const float         listIconEm = iconEm * LIST_ICON_SCALE;
        const bool          bHasIconSizeChanged = std::abs(iconEm - m_gridIconEm) > 0.001f;
        const Chicane::Vec2 gap(bIsVertical ? 0.0f : GRID_GAP_EM * em, (bIsVertical ? LIST_GAP_EM : GRID_GAP_EM) * em);
        const Chicane::Vec2 cell(
            bIsVertical ? std::max(view.x, 1.0f) : iconEm * em,
            bIsVertical ? (listIconEm + LIST_ROW_PAD_EM) * em : (iconEm * em)
        );

        m_gridLayout = layout;
        m_gridIconEm = iconEm;

        const Chicane::Vec2 stride(std::max(cell.x + gap.x, 1.0f), std::max(cell.y + gap.y, 1.0f));

        std::size_t columns = 1;

        if (!bIsVertical && view.x > 0.0f)
        {
            columns = std::max(static_cast<std::size_t>(1), static_cast<std::size_t>(view.x / stride.x));
        }

        const std::size_t   rows = (count + columns - 1) / columns;
        const Chicane::Vec2 contentSize(
            bIsVertical ? view.x : (columns * cell.x + (columns > 0 ? (columns - 1) * gap.x : 0.0f)),
            rows * cell.y + (rows > 0 ? (rows - 1) * gap.y : 0.0f)
        );

        if (scrollable)
        {
            scrollable->setVirtualContentSize(Chicane::Vec2(std::max(contentSize.x, view.x), contentSize.y));
            scrollable->setScroll(bHasLayoutChanged ? Chicane::Vec2::sZero() : scrollable->getScroll());
        }

        const float scrollY  = scrollable ? scrollable->getScroll().y : 0.0f;
        int         firstRow = static_cast<int>(std::floor(scrollY / stride.y)) - TILE_OVERSCAN_ROWS;
        int         lastRow  = static_cast<int>(std::floor((scrollY + view.y) / stride.y)) + TILE_OVERSCAN_ROWS;
        const int   maxRow   = static_cast<int>(rows == 0 ? 0 : rows - 1);

        firstRow = std::max(0, firstRow);
        lastRow  = std::min(maxRow, std::max(firstRow, lastRow));

        const std::size_t first  = static_cast<std::size_t>(firstRow) * columns;
        const std::size_t last   = std::min(count - 1, static_cast<std::size_t>(lastRow + 1) * columns - 1);
        const std::size_t window = last >= first ? (last - first + 1) : 0;

        while (m_tiles.size() < window)
        {
            m_tiles.push_back(createTile());
        }

        while (m_tiles.size() > window)
        {
            ExplorerItem* extra = m_tiles.back();

            m_tiles.pop_back();
            content->removeChild(extra);
        }

        for (std::size_t i = 0; i < m_tiles.size(); i++)
        {
            ExplorerItem* tile = m_tiles.at(i);

            const std::size_t   dataIndex = first + i;
            const std::size_t   column    = dataIndex % columns;
            const std::size_t   row       = dataIndex / columns;
            const Chicane::Vec2 slot =
                bIsVertical ? Chicane::Vec2(0.0f, static_cast<float>(row) * stride.y)
                            : Chicane::Vec2(static_cast<float>(column) * stride.x, static_cast<float>(row) * stride.y);

            const bool bShouldRestyle = bHasLayoutChanged || bHasIconSizeChanged;

            tile->bind(&gridItems.at(dataIndex), static_cast<int>(dataIndex), slot, bShouldRestyle);
        }
    }

    ExplorerItem* Explorer::createTile()
    {
        Chicane::Grid::Component* content = findGridContent();
        ExplorerItem*             tile =
            dynamic_cast<ExplorerItem*>(Chicane::Grid::Component::sCreate(m_tileDocument.getFirstChild()));

        if (content && tile)
        {
            content->addChild(tile);
        }

        return tile;
    }

    Chicane::Grid::Component* Explorer::findGridContent()
    {
        if (m_gridContent)
        {
            return m_gridContent;
        }

        for (Chicane::Grid::Component* child : getChildrenFlat())
        {
            if (child && child->getId().equals(GRID_CONTENT_ID))
            {
                m_gridContent = child;

                break;
            }
        }

        return m_gridContent;
    }

    void Explorer::ensureListed(Chicane::FileSystem::Item& inFolder)
    {
        if (inFolder.type != Chicane::FileSystem::ItemType::Folder)
        {
            return;
        }

        const std::string key = sToPathKey(inFolder.path).toStandard();

        if (m_listedPaths.find(key) != m_listedPaths.end())
        {
            return;
        }

        Chicane::FileSystem::requestLs(inFolder.path);
    }

    void Explorer::pumpListings()
    {
        std::vector<Chicane::FileSystem::Listing> ready;

        Chicane::FileSystem::pumpLs(ready);

        if (ready.empty())
        {
            return;
        }

        bool bDidApply = false;

        for (Chicane::FileSystem::Listing& listing : ready)
        {
            const Chicane::String      key    = sToPathKey(listing.path);
            Chicane::FileSystem::Item* folder = findFolder(m_rootFolder, key);

            if (!folder)
            {
                continue;
            }

            folder->children = std::move(listing.children);

            m_listedPaths.insert(key.toStandard());

            bDidApply = true;
        }

        if (!bDidApply)
        {
            return;
        }

        {
            Chicane::FileSystem::Item* displayed = findFolder(m_rootFolder, sToPathKey(explorerFolder.path));

            const bool bHasDisplayed = static_cast<bool>(displayed);

            if (bHasDisplayed)
            {
                explorerFolder = *displayed;
            }

            if (!bHasDisplayed)
            {
                explorerFolder = m_rootFolder;
            }
        }

        rebuildTree();
        refreshGrid();
    }

    const Chicane::FileSystem::Item* Explorer::findFolder(
        const Chicane::FileSystem::Item& inRoot, const Chicane::String& inPath
    ) const
    {
        if (sToPathKey(inRoot.path).equals(inPath))
        {
            return &inRoot;
        }

        for (const Chicane::FileSystem::Item& child : inRoot.children)
        {
            if (const Chicane::FileSystem::Item* found = findFolder(child, inPath))
            {
                return found;
            }
        }

        return nullptr;
    }

    Chicane::FileSystem::Item* Explorer::findFolder(Chicane::FileSystem::Item& inRoot, const Chicane::String& inPath)
    {
        return const_cast<Chicane::FileSystem::Item*>(
            findFolder(static_cast<const Chicane::FileSystem::Item&>(inRoot), inPath)
        );
    }

    void Explorer::expandAncestors(const Chicane::String& inPath)
    {
        for (const Chicane::FileSystem::Item& child : m_rootFolder.children)
        {
            if (expandAncestorsFrom(child, inPath))
            {
                return;
            }
        }
    }

    bool Explorer::expandAncestorsFrom(const Chicane::FileSystem::Item& inItem, const Chicane::String& inPath)
    {
        if (sToPathKey(inItem.path).equals(inPath))
        {
            return true;
        }

        for (const Chicane::FileSystem::Item& child : inItem.children)
        {
            if (!expandAncestorsFrom(child, inPath))
            {
                continue;
            }

            m_expandedPaths.insert(sToPathKey(inItem.path).toStandard());

            return true;
        }

        return false;
    }
}
