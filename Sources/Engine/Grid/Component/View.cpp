#include "Chicane/Grid/Component/View.reflected.hpp"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <unordered_set>

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Tracer.hpp"
#include "Chicane/Core/Input/Keyboard/Event.hpp"
#include "Chicane/Core/Input/Mouse/Button/Event.hpp"
#include "Chicane/Core/Input/Mouse/Motion/Event.hpp"
#include "Chicane/Core/Input/Mouse/Wheel/Event.hpp"
#include "Chicane/Core/Input/Text/Event.hpp"
#include "Chicane/Core/Script/Channel.hpp"

#include "Chicane/Grid/Component/Text/Glyph.hpp"
#include "Chicane/Grid/Component/View/InputQueue/Event.hpp"
#include "Chicane/Grid/Component/Script.hpp"

namespace Chicane
{
    namespace Grid
    {
        View::View()
            : Container(TAG_ID),
              m_flags(ViewFlags::AdvanceTicks),
              m_routing(),
              m_interaction(),
              m_scriptState()
        {
            m_interaction.inputs = std::make_unique<ViewInputQueue>();
            m_hierarchy.root     = this;
            m_hierarchy.parent   = this;
        }

        View::View(Box::Engine* inBox)
            : View()
        {
            m_scriptState.box = inBox;
        }

        View::View(const FileSystem::Path& inTemplate, const FileSystem::Path& inStyle)
            : View()
        {
            load(inTemplate, inStyle);
        }

        static void releaseScripts(Component* inComponent)
        {
            if (!inComponent)
            {
                return;
            }

            const std::vector<Component*> children = inComponent->getChildren();
            inComponent->releaseScript();

            for (Component* child : children)
            {
                releaseScripts(child);
            }
        }

        View::~View()
        {
            releaseScripts(this);
        }

        Box::Engine* View::getBox() const
        {
            return m_scriptState.box;
        }

        void View::setBox(Box::Engine* inBox)
        {
            m_scriptState.box = inBox;
        }

        Instance* View::getInstance() const
        {
            return m_scriptState.instance;
        }

        void View::setInstance(Instance* inInstance)
        {
            m_scriptState.instance = inInstance;
        }

        void View::enqueueFromScene(const Script::Event& inEvent)
        {
            m_scriptState.fromScene.push(inEvent);
        }

        bool View::hasFlags(ViewFlags inFlag) const
        {
            return has(m_flags, inFlag);
        }

        ViewFlags View::getFlags() const
        {
            return m_flags;
        }

        void View::setFlags(ViewFlags inFlag, bool bInIsEnabled)
        {
            if (bInIsEnabled)
            {
                m_flags |= inFlag;

                return;
            }

            m_flags &= ~inFlag;
        }

        void View::setAdvanceTicks(bool bInAdvanceTicks)
        {
            setFlags(ViewFlags::AdvanceTicks, bInAdvanceTicks);
        }

        void View::tick(float inDelta)
        {
            if (getRoot() != this)
            {
                Container::tick(inDelta);
                pumpEvents();

                return;
            }

            CH_TRACER_SCOPE_SLICE("UI", "Layout", "Tick");

            {
                CH_TRACER_SCOPE_SLICE("UI", "Layout", "Events");
                pumpEvents();
            }

            if (has(m_flags, ViewFlags::AdvanceTicks))
            {
                CH_TRACER_SCOPE_SLICE("UI", "Layout", "Tree");
                Container::tick(inDelta);
            }

            m_interaction.roundedAncestors.clear();

            ComponentPaintContext context;
            context.roundedAncestors = &m_interaction.roundedAncestors;

            {
                CH_TRACER_SCOPE_SLICE("UI", "Layout", "Paint");
                paint(context);
            }

            {
                CH_TRACER_SCOPE_SLICE("UI", "Layout", "Input");
                pump();
            }

            {
                CH_TRACER_SCOPE_SLICE("UI", "Layout", "Pointer");
                m_interaction.pointer.store(resolvePointer(), std::memory_order_relaxed);
            }
        }

        void View::collectDrawables(std::vector<Component*>& outComponents)
        {
            outComponents.clear();

            sAppendDrawables(this, outComponents);
        }

        void View::sAppendDrawables(Component* inComponent, std::vector<Component*>& outComponents)
        {
            if (!inComponent)
            {
                return;
            }

            std::unordered_set<const Component*> visited;
            std::vector<Component*>              stack;
            stack.push_back(inComponent);

            while (!stack.empty())
            {
                Component* node = stack.back();
                stack.pop_back();

                if (!node || !node->isDisplayable() || !visited.insert(node).second)
                {
                    continue;
                }

                if (node->isDrawable())
                {
                    outComponents.push_back(node);
                }

                const std::vector<Component*>& children = node->getPaintChildren();
                for (auto it = children.rbegin(); it != children.rend(); it++)
                {
                    if (*it)
                    {
                        stack.push_back(*it);
                    }
                }
            }
        }

        void View::load(const FileSystem::Path& inTemplate, const FileSystem::Path& inStyle)
        {
            Component::load(inTemplate, inStyle);

            if (!inTemplate.isEmpty() && !String(m_file.source.getName()).equals(TAG_ID))
            {
                throw std::runtime_error("UI document root element must be a " + String(TAG_ID));
            }

            m_routing.path = getAttribute(PATH_ATTRIBUTE_NAME);
        }

        std::uint64_t View::subscribe(const String& inName, std::function<void(const String&)> inCallback)
        {
            return m_scriptState.bus.subscribe(inName, std::move(inCallback));
        }

        std::uint64_t View::subscribe(
            const String& inId, const String& inName, std::function<void(const String&)> inCallback
        )
        {
            return m_scriptState.bus.subscribe(inId, inName, std::move(inCallback));
        }

        void View::unsubscribe(std::uint64_t inToken)
        {
            m_scriptState.bus.unsubscribe(inToken);
        }

        void View::send(const String& inName, const String& inData)
        {
            receive(inName, inData);

            Script::Channel::pushToScene(getInstance(), {inName, inData});
        }

        void View::sendTo(const String& inId, const String& inName, const String& inData)
        {
            if (inId.isEmpty())
            {
                send(inName, inData);

                return;
            }

            receive(inId, inName, inData);

            Script::Channel::pushToScene(getInstance(), {inName, inData, inId});
        }

        void View::receive(const String& inName, const String& inData)
        {
            m_scriptState.bus.send(inName, inData);
        }

        void View::receive(const String& inId, const String& inName, const String& inData)
        {
            m_scriptState.bus.send(inId, inName, inData);
        }

        void View::pumpEvents()
        {
            for (const Script::Event& event : m_scriptState.fromScene.drain())
            {
                if (event.id.isEmpty())
                {
                    receive(event.name, event.data);

                    continue;
                }

                receive(event.id, event.name, event.data);
            }
        }

        bool View::callLuaGlobal(const String& inName, const std::vector<String>& inArgs)
        {
            return callScript(inName, inArgs);
        }

        void View::addRoute(const Route& inRoute)
        {
            for (Route& route : m_routing.routes)
            {
                if (!route.path.equals(inRoute.path))
                {
                    continue;
                }

                route = inRoute;

                return;
            }

            m_routing.routes.push_back(inRoute);
        }

        void View::navigate(const String& inPath)
        {
            m_routing.route = inPath;
        }

        const String& View::getRoute() const
        {
            return m_routing.route;
        }

        const Route* View::findRoute(const String& inPath) const
        {
            for (const Route& route : m_routing.routes)
            {
                if (route.path.equals(inPath))
                {
                    return &route;
                }
            }

            return nullptr;
        }

        std::vector<Component*> View::getChildrenAt(const Vec2& inLocation) const
        {
            std::vector<Component*> contenders;
            for (Component* child : getChildrenFlat())
            {
                if (!child->isDisplayable())
                {
                    continue;
                }

                if (!child->getDrawBounds().contains(inLocation))
                {
                    continue;
                }

                if (!child->containsPoint(inLocation))
                {
                    continue;
                }

                contenders.push_back(child);
            }

            std::sort(
                contenders.begin(),
                contenders.end(),
                [](Component* inA, Component* inB) { return inA->getDepth() > inB->getDepth(); }
            );

            return contenders;
        }

        const StyleFile& View::getStyleFile() const
        {
            if (m_styleState.styles)
            {
                return *m_styleState.styles;
            }

            return StyleFile::sEmpty();
        }

        Component* View::resolveHit(Component* inHit) const
        {
            Component* node = inHit;
            while (node && node->getTag().equals(TextGlyph::TAG_ID))
            {
                node = node->getParent();
            }

            if (node == this)
            {
                return nullptr;
            }

            return node;
        }

        Component* View::resolveFocus(Component* inHit) const
        {
            Component* node = inHit;
            while (node && node != this)
            {
                if (node->isFocusable())
                {
                    return node;
                }

                if (node->isRoot())
                {
                    break;
                }

                node = node->getParent();
            }

            return nullptr;
        }

        void View::handle(const WindowEvent& inEvent)
        {
            if (inEvent.type == WindowEventType::WindowMouseLeave)
            {
                syncHovered(nullptr);

                return;
            }

            if (inEvent.type == WindowEventType::WindowFocusLost || inEvent.type == WindowEventType::WindowFocusGained)
            {
                if (inEvent.type == WindowEventType::WindowFocusLost)
                {
                    syncDragging(nullptr);
                }

                if (m_interaction.focused)
                {
                    m_interaction.focused->onEvent(inEvent);
                }

                return;
            }

            if (inEvent.type == WindowEventType::MouseButtonUp)
            {
                Input::MouseButtonEvent event = *static_cast<Input::MouseButtonEvent*>(inEvent.data);
                if (event.button == Input::MouseButton::Left)
                {
                    syncDragging(nullptr);
                }
            }

            if (inEvent.type == WindowEventType::MouseButtonUp || inEvent.type == WindowEventType::MouseMotion)
            {
                if (inEvent.type == WindowEventType::MouseMotion && inEvent.data)
                {
                    const Input::MouseMotionEvent event = *static_cast<Input::MouseMotionEvent*>(inEvent.data);
                    m_interaction.cursor                = event.location;
                    syncHovered(resolveHit(getHitAt(event.location)));
                }

                if (broadcastEvent(inEvent) && inEvent.type != WindowEventType::MouseMotion)
                {
                    return;
                }
            }

            if (inEvent.type == WindowEventType::MouseButtonDown)
            {
                Input::MouseButtonEvent event = *static_cast<Input::MouseButtonEvent*>(inEvent.data);
                m_interaction.cursor          = event.location;
                Component* hit                = resolveHit(getHitAt(event.location));
                syncHovered(hit);
                syncFocused(resolveFocus(hit));
                const bool bWasConsumed = bubbleEvent(inEvent, event.location);

                Component* node = hit;
                while (node && node != this)
                {
                    node->click();

                    if (node->isRoot())
                    {
                        break;
                    }

                    node = node->getParent();
                }

                if (event.button == Input::MouseButton::Left)
                {
                    syncDragging(hit);
                }

                if (!bWasConsumed)
                {
                    onEvent(inEvent);
                }
            }

            if (inEvent.type == WindowEventType::MouseWheel)
            {
                Input::MouseWheelEvent event = *static_cast<Input::MouseWheelEvent*>(inEvent.data);
                if (bubbleEvent(inEvent, event.location))
                {
                    return;
                }

                Component* node = m_interaction.hovered;
                while (node && node != this)
                {
                    if (node->onEvent(inEvent))
                    {
                        return;
                    }

                    if (node->isRoot())
                    {
                        break;
                    }

                    node = node->getParent();
                }
            }

            if (inEvent.type == WindowEventType::KeyDown || inEvent.type == WindowEventType::KeyUp ||
                inEvent.type == WindowEventType::TextInput)
            {
                Component* node = m_interaction.focused;
                while (node && node != this)
                {
                    if (node->onEvent(inEvent))
                    {
                        return;
                    }

                    if (node->isRoot())
                    {
                        break;
                    }

                    node = node->getParent();
                }
            }
        }

        WindowCursor View::getPointer() const
        {
            return m_interaction.pointer.load(std::memory_order_relaxed);
        }

        const Vec2& View::getCursor() const
        {
            return m_interaction.cursor;
        }

        Component* View::getHovered() const
        {
            return m_interaction.hovered;
        }

        WindowCursor View::resolvePointer() const
        {
            Component* node = m_interaction.hovered;
            while (node)
            {
                if (!node->getStyle().cursor.getRaw().isEmpty())
                {
                    return node->getStyle().cursor.get();
                }

                if (node->isRoot() || !node->hasParent())
                {
                    break;
                }

                node = node->getParent();
            }

            return WindowCursor::Default;
        }

        void View::post(const WindowEvent& inEvent)
        {
            switch (inEvent.type)
            {
            case WindowEventType::WindowMouseLeave:
            case WindowEventType::WindowFocusLost:
            case WindowEventType::WindowFocusGained:
            case WindowEventType::MouseMotion:
            case WindowEventType::MouseButtonDown:
            case WindowEventType::MouseButtonUp:
            case WindowEventType::MouseWheel:
            case WindowEventType::KeyDown:
            case WindowEventType::KeyUp:
            case WindowEventType::TextInput:
                break;

            default:
                return;
            }

            ViewInputQueue&   queue = *m_interaction.inputs;
            const std::size_t write = queue.write.load(std::memory_order_relaxed);
            const std::size_t next  = (write + 1) % ViewInputQueue::CAPACITY;

            if (next == queue.read.load(std::memory_order_acquire))
            {
                return;
            }

            ViewInputQueueEvent& slot = queue.events.at(write);
            slot.type                 = inEvent.type;

            if (inEvent.data)
            {
                switch (inEvent.type)
                {
                case WindowEventType::MouseMotion:
                    slot.motion = *static_cast<const Input::MouseMotionEvent*>(inEvent.data);

                    break;

                case WindowEventType::MouseButtonDown:
                case WindowEventType::MouseButtonUp:
                    slot.button = *static_cast<const Input::MouseButtonEvent*>(inEvent.data);

                    break;

                case WindowEventType::MouseWheel:
                    slot.wheel = *static_cast<const Input::MouseWheelEvent*>(inEvent.data);

                    break;

                case WindowEventType::KeyDown:
                case WindowEventType::KeyUp:
                    slot.keyboard = *static_cast<const Input::KeyboardEvent*>(inEvent.data);

                    break;

                case WindowEventType::TextInput:
                    slot.text = *static_cast<const Input::TextEvent*>(inEvent.data);

                    break;

                default:
                    break;
                }
            }

            queue.write.store(next, std::memory_order_release);
        }

        void View::pump()
        {
            ViewInputQueue&   queue = *m_interaction.inputs;
            std::size_t       read  = queue.read.load(std::memory_order_relaxed);
            const std::size_t write = queue.write.load(std::memory_order_acquire);

            while (read != write)
            {
                ViewInputQueueEvent& slot = queue.events.at(read);

                if (slot.type == WindowEventType::MouseMotion)
                {
                    std::size_t peek            = (read + 1) % ViewInputQueue::CAPACITY;
                    bool        bHasLaterMotion = false;
                    while (peek != write)
                    {
                        if (queue.events.at(peek).type == WindowEventType::MouseMotion)
                        {
                            bHasLaterMotion = true;

                            break;
                        }

                        peek = (peek + 1) % ViewInputQueue::CAPACITY;
                    }

                    if (bHasLaterMotion)
                    {
                        read = (read + 1) % ViewInputQueue::CAPACITY;

                        continue;
                    }
                }

                WindowEvent event;
                event.type = slot.type;

                switch (slot.type)
                {
                case WindowEventType::MouseMotion:
                    event.data = &slot.motion;

                    break;

                case WindowEventType::MouseButtonDown:
                case WindowEventType::MouseButtonUp:
                    event.data = &slot.button;

                    break;

                case WindowEventType::MouseWheel:
                    event.data = &slot.wheel;

                    break;

                case WindowEventType::KeyDown:
                case WindowEventType::KeyUp:
                    event.data = &slot.keyboard;

                    break;

                case WindowEventType::TextInput:
                    event.data = &slot.text;

                    break;

                default:
                    event.data = nullptr;

                    break;
                }

                handle(event);

                read = (read + 1) % ViewInputQueue::CAPACITY;
            }

            queue.read.store(read, std::memory_order_release);
        }

        void View::clearInteraction(Component* inComponent)
        {
            if (m_interaction.hovered == inComponent)
            {
                m_interaction.hovered = nullptr;
            }

            if (m_interaction.focused == inComponent)
            {
                m_interaction.focused = nullptr;
            }

            if (m_interaction.dragging == inComponent)
            {
                syncDragging(nullptr);
            }
        }

        void View::focusOn(Component* inComponent)
        {
            syncFocused(inComponent);
        }

        void View::syncHovered(Component* inComponent)
        {
            Component* hit = (inComponent == this) ? nullptr : inComponent;

            if (m_interaction.hovered == hit)
            {
                return;
            }

            std::vector<Component*> next;
            Component*              node = hit;
            while (node && node != this)
            {
                next.push_back(node);

                if (node->isRoot())
                {
                    break;
                }

                node = node->getParent();
            }

            std::vector<Component*> previous;
            node = m_interaction.hovered;
            while (node && node != this)
            {
                previous.push_back(node);

                if (node->isRoot())
                {
                    break;
                }

                node = node->getParent();
            }

            auto contains = [](const std::vector<Component*>& inChain, Component* inNode)
            { return std::find(inChain.begin(), inChain.end(), inNode) != inChain.end(); };

            Component* shallowestLeave = nullptr;
            for (Component* candidate : previous)
            {
                if (!contains(next, candidate))
                {
                    shallowestLeave = candidate;
                }
            }

            for (Component* candidate : previous)
            {
                if (!contains(next, candidate))
                {
                    candidate->setHovered(false, candidate == shallowestLeave);
                }
            }

            Component* shallowestEnter = nullptr;
            for (Component* candidate : next)
            {
                if (!contains(previous, candidate))
                {
                    shallowestEnter = candidate;
                }
            }

            for (auto it = next.rbegin(); it != next.rend(); it++)
            {
                if (!contains(previous, *it))
                {
                    (*it)->setHovered(true, *it == shallowestEnter);
                }
            }

            m_interaction.hovered = hit;
        }

        void View::syncFocused(Component* inComponent)
        {
            Component* next = (inComponent == this) ? nullptr : inComponent;

            if (m_interaction.focused == next)
            {
                return;
            }

            if (m_interaction.focused)
            {
                m_interaction.focused->setFocused(false);
            }

            m_interaction.focused = next;

            if (m_interaction.focused)
            {
                m_interaction.focused->setFocused(true);
            }
        }

        void View::syncDragging(Component* inComponent)
        {
            Component* hit = (inComponent == this) ? nullptr : inComponent;

            if (m_interaction.dragging == hit)
            {
                return;
            }

            std::vector<Component*> next;
            Component*              node = hit;
            while (node && node != this)
            {
                next.push_back(node);

                if (node->isRoot())
                {
                    break;
                }

                node = node->getParent();
            }

            std::vector<Component*> previous;
            node = m_interaction.dragging;
            while (node && node != this)
            {
                previous.push_back(node);

                if (node->isRoot())
                {
                    break;
                }

                node = node->getParent();
            }

            auto contains = [](const std::vector<Component*>& inChain, Component* inNode)
            { return std::find(inChain.begin(), inChain.end(), inNode) != inChain.end(); };

            Component* shallowestLeave = nullptr;
            for (Component* candidate : previous)
            {
                if (!contains(next, candidate))
                {
                    shallowestLeave = candidate;
                }
            }

            for (Component* candidate : previous)
            {
                if (!contains(next, candidate))
                {
                    candidate->setDragging(false, candidate == shallowestLeave);
                }
            }

            Component* shallowestEnter = nullptr;
            for (Component* candidate : next)
            {
                if (!contains(previous, candidate))
                {
                    shallowestEnter = candidate;
                }
            }

            for (auto it = next.rbegin(); it != next.rend(); it++)
            {
                if (!contains(previous, *it))
                {
                    (*it)->setDragging(true, *it == shallowestEnter);
                }
            }

            m_interaction.dragging = hit;
        }
    }
}
