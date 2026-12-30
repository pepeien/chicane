#include "Chicane/Grid/View.hpp"

#include <exception>
#include <functional>

#include "Chicane/Box/Font.hpp"
#include "Chicane/Core/Color.hpp"
#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Log.hpp"
#include "Chicane/Core/Input/Keyboard/Event.hpp"
#include "Chicane/Core/Input/Mouse/Button.hpp"
#include "Chicane/Core/Input/Mouse/Button/Event.hpp"
#include "Chicane/Core/Input/Mouse/Motion/Event.hpp"
#include "Chicane/Core/Input/Mouse/Wheel/Event.hpp"
#include "Chicane/Core/Input/Text/Event.hpp"
#include "Chicane/Core/Reflection/Type/Info.hpp"
#include "Chicane/Core/Reflection/Type/Registry.hpp"
#include "Chicane/Core/Script/Channel.hpp"
#include "Chicane/Core/Window/Event/Type.hpp"

#include "Chicane/Grid/AutoRegister.hpp"
#include "Chicane/Grid/Bind.hpp"
#include "Chicane/Grid/Compiler.hpp"
#include "Chicane/Grid/Component.hpp"
#include "Chicane/Grid/Component/PaintContext.hpp"
#include "Chicane/Grid/Component/Scope.hpp"
#include "Chicane/Grid/Component/Text.hpp"
#include "Chicane/Grid/Component/Script.hpp"
#include "Chicane/Grid/Component/View.hpp"
#include "Chicane/Grid/Script/Node.hpp"
#include "Chicane/Grid/Layout.hpp"
#include "Chicane/Grid/Paint.hpp"
#include "Chicane/Grid/Style.hpp"

namespace Chicane
{
    namespace Grid
    {
        View::View()
            : Container("View"),
              m_root(InvalidNode),
              m_box(nullptr),
              m_instance(nullptr),
              m_ui(),
              m_scriptState(),
              m_bDisplayDirty(false),
              m_bAdvanceTicks(true),
              m_pointer(Vec2::sZero()),
              m_hovered(InvalidNode)
        {
            m_hierarchy.root   = this;
            m_hierarchy.parent = this;

            style.display.setRaw(Style::DISPLAY_TYPE_FLEX);
            style.flex.direction.setRaw(Style::FLEX_DIRECTION_TYPE_COLUMN);
            style.width.value.setRaw("100%");
            style.height.value.setRaw("100%");

            m_ui.inputs = std::make_unique<ViewInputQueue>();
        }

        View::View(Chicane::Box::Engine* inBox)
            : View()
        {
            m_box = inBox;
        }

        View::~View()
        {
            reset();
        }

        void View::releaseGraftedHosts()
        {
            for (Component*& host : m_document.hosts)
            {
                delete host;

                host = nullptr;
            }
        }

        void View::mountGraftedHosts()
        {
            releaseGraftedHosts();

            if (m_document.hosts.size() < m_document.tag.size())
            {
                m_document.hosts.resize(m_document.tag.size(), nullptr);
            }

            for (NodeId id = 1; id < m_document.tag.size(); ++id)
            {
                if (!m_frame.alive(id) || id >= m_document.grafted.size() || m_document.grafted[id] == 0)
                {
                    continue;
                }

                const AutoRegisterType* info = AutoRegister::find(m_document.tag[id]);

                if (!info)
                {
                    continue;
                }

                const ReflectionTypeInfo* type = ReflectionTypeRegistry::sInstance().find(info->type);

                if (!type)
                {
                    continue;
                }

                XmlDocument xml;

                xml.appendChild(m_document.tag[id]);

                XmlNode node = xml.getFirstChild();

                if (id < m_document.rawAttrs.size())
                {
                    for (const Attr& attr : m_document.rawAttrs[id])
                    {
                        Xml::addAttribute(node, m_document.keyName(attr.key), attr.value);
                    }
                }

                Component* host = nullptr;
                try
                {
                    host = type->create<Component>({node});
                }
                catch (const std::exception&)
                {
                    host = nullptr;
                }

                if (!host)
                {
                    continue;
                }

                host->setRoot(this);
                host->setParent(this);

                m_document.hosts[id] = host;
            }
        }

        void View::tickGraftedHosts()
        {
            const float delta = m_bAdvanceTicks ? m_tickDelta : 0.0f;

            for (Component* host : m_document.hosts)
            {
                if (host)
                {
                    host->advance(delta);
                }
            }
        }

        void View::reset()
        {
            m_ui.hovered  = nullptr;
            m_ui.focused  = nullptr;
            m_ui.dragging = nullptr;

            const std::vector<Component*> children = getChildren();

            for (Component* child : children)
            {
                releaseChild(child);

                delete child;
            }

            releaseGraftedHosts();
            releaseScript();
            m_scriptNodes.clear();
            m_document.reset();
            m_frame.reset();

            m_program       = Program();
            m_root          = InvalidNode;
            m_bDisplayDirty = false;
        }

        void View::compileRoot(const XmlNode& inRoot)
        {
            m_root = compile(m_document, m_frame, inRoot);

            mountGraftedHosts();
        }

        void View::mergeDecal(const FileSystem::Path& inDecal)
        {
            if (!FileSystem::exists(inDecal))
            {
                return;
            }

            m_program.append(Program::parse(FileSystem::readString(inDecal)));
        }

        void View::load(const FileSystem::Path& inGrid, const FileSystem::Path& inDecal)
        {
            XmlDocument      xml      = Xml::load(inGrid);
            FileSystem::Path flagPath = inGrid.withExtension(ComponentScript::EXTENSION);

            if (const AutoRegisterType* info = AutoRegister::find(typeid(*this)))
            {
                if (!info->script.isEmpty())
                {
                    flagPath = info->script;
                }
            }

            const String flag = FileSystem::exists(flagPath) ? FileSystem::readString(flagPath) : String();

            reset();

            m_program = Program::parse(FileSystem::exists(inDecal) ? FileSystem::readString(inDecal) : String());
            m_document.flagSource = flag;

            compileRoot(xml.getFirstChild());

            for (const FileSystem::Path& extra : m_document.extraDecals)
            {
                mergeDecal(extra);
            }

            rebuildRoutes();
            loadScript(inGrid);
        }

        void View::spawn()
        {
            if (AutoRegister::find(typeid(*this)) && m_root == InvalidNode && getChildren().empty())
            {
                load();
            }

            onLoad();
        }

        void View::load()
        {
            const AutoRegisterType* info = AutoRegister::find(typeid(*this));

            if (!info)
            {
                throw std::runtime_error("Grid view is missing CH_GRID_TYPE");
            }

            load(info->templ, info->style);

            for (const std::type_index& imported : info->imports)
            {
                Component::import(imported);
            }
        }

        void View::loadSource(const String& inGridXml, const String& inDecal)
        {
            XmlDocument xml;

            xml.loadBuffer(inGridXml.toChar(), inGridXml.size());

            reset();

            m_program = Program::parse(inDecal);

            compileRoot(xml.getFirstChild());
            rebuildRoutes();
        }

        void View::import(const FileSystem::Path& inGrid, const FileSystem::Path& inDecal)
        {
            XmlDocument      xml      = Xml::load(inGrid);
            FileSystem::Path flagPath = inGrid.withExtension(ComponentScript::EXTENSION);

            if (const AutoRegisterType* info = AutoRegister::find(typeid(*this)))
            {
                if (!info->script.isEmpty())
                {
                    flagPath = info->script;
                }
            }

            const String flag = FileSystem::exists(flagPath) ? FileSystem::readString(flagPath) : String();

            reset();

            m_program = Program::parse(FileSystem::exists(inDecal) ? FileSystem::readString(inDecal) : String());
            m_document.flagSource = flag;

            build(xml.getFirstChild(), inDecal);
            rebuildRoutes();
            loadScript(inGrid);
        }

        void View::importUi()
        {
            const AutoRegisterType* info = AutoRegister::find(typeid(*this));

            if (!info)
            {
                throw std::runtime_error("Grid view is missing CH_GRID_TYPE");
            }

            import(info->templ, info->style);

            for (const std::type_index& imported : info->imports)
            {
                Component::import(imported);
            }
        }

        void View::include(const String& inTag, const FileSystem::Path& inGrid, const FileSystem::Path& inDecal)
        {
            Document::registerInclude(inTag, inGrid, inDecal);
        }

        void View::includeSource(const String& inTag, const String& inGridXml)
        {
            Document::registerIncludeSource(inTag, inGridXml);
        }

        void View::setSize(Vec2 inSize)
        {
            if (inSize == m_frame.viewport)
            {
                return;
            }

            m_frame.viewport = inSize;

            Container::setSize(inSize);
            markStyleDirty();
            markLayoutDirty();

            if (m_root != InvalidNode)
            {
                m_frame.mark(m_root, DirtyBit::Style | DirtyBit::Layout | DirtyBit::Paint);
            }
        }

        const Vec2& View::getSize() const
        {
            return m_frame.viewport;
        }

        void View::set(const String& inKey, const String& inValue)
        {
            m_document.set(inKey, inValue);
        }

        void View::setList(const String& inKey, const std::vector<String>& inValues)
        {
            m_document.setList(inKey, inValues);
        }

        void View::setBox(Chicane::Box::Engine* inBox)
        {
            m_box             = inBox;
            m_scriptState.box = inBox;
        }

        Chicane::Box::Engine* View::getBox() const
        {
            return m_box;
        }

        void View::setInstance(Instance* inInstance)
        {
            m_instance             = inInstance;
            m_scriptState.instance = inInstance;
        }

        Instance* View::getInstance() const
        {
            return m_instance;
        }

        void View::bindHost(const void* inInstance, const std::type_info& inType)
        {
            if (m_document.hostInstance == inInstance && m_document.hostType == &inType)
            {
                return;
            }

            m_document.bindHost(inInstance, inType);

            if (m_root != InvalidNode)
            {
                m_frame.mark(m_root, DirtyBit::Bind);
            }
        }

        void View::invalidate(Dirty inBits)
        {
            if (m_root != InvalidNode)
            {
                m_frame.mark(m_root, inBits);
            }
        }

        void View::setClassToken(const String& inClass, const String& inToken, bool bOn)
        {
            if (inClass.isEmpty() || inToken.isEmpty())
            {
                return;
            }

            if (hasChildren())
            {
                std::function<void(Component*)> visit = [&](Component* node)
                {
                    if (!node)
                    {
                        return;
                    }

                    if (node->getClassList().contains(inClass))
                    {
                        if (bOn)
                        {
                            node->getClassList().add(inToken);
                        }
                        else
                        {
                            node->getClassList().remove(inToken);
                        }
                    }

                    for (Component* child : node->getChildren())
                    {
                        visit(child);
                    }
                };

                visit(this);

                return;
            }

            for (NodeId id = 1; id < m_frame.size(); ++id)
            {
                if (!m_frame.alive(id) || !m_document.hasClass(id, inClass))
                {
                    continue;
                }

                const bool bHas = m_document.hasClass(id, inToken);

                if (bHas == bOn)
                {
                    continue;
                }

                m_document.setClassToken(id, inToken, bOn);
                m_frame.mark(id, DirtyBit::Style);
            }
        }

        void View::setText(const String& inClass, const String& inText)
        {
            if (inClass.isEmpty())
            {
                return;
            }

            if (hasChildren())
            {
                std::function<void(Component*)> visit = [&](Component* node)
                {
                    if (!node)
                    {
                        return;
                    }

                    if (node->getClassList().contains(inClass))
                    {
                        if (Text* text = dynamic_cast<Text*>(node))
                        {
                            text->setText(inText);
                        }
                    }

                    for (Component* child : node->getChildren())
                    {
                        visit(child);
                    }
                };

                visit(this);

                return;
            }

            for (NodeId id = 1; id < m_frame.size(); ++id)
            {
                if (!m_frame.alive(id) || !m_document.hasClass(id, inClass))
                {
                    continue;
                }

                if (id < m_document.boundText.size() && m_document.boundText[id] == inText)
                {
                    continue;
                }

                if (id < m_document.rawText.size())
                {
                    m_document.rawText[id] = inText;
                }

                if (id < m_document.boundText.size())
                {
                    m_document.boundText[id] = inText;
                }

                m_frame.mark(id, DirtyBit::Layout | DirtyBit::Paint);
            }
        }

        NodeId View::findNode(const String& inSelector) const
        {
            if (inSelector.isEmpty())
            {
                return InvalidNode;
            }

            const bool bById = inSelector.startsWith(Style::ID_SELECTOR);
            String     token = inSelector;

            if (bById || token.startsWith(Style::CLASS_SELECTOR))
            {
                token = token.substr(1);
            }

            if (token.isEmpty())
            {
                return InvalidNode;
            }

            for (NodeId id = 1; id < m_frame.size(); ++id)
            {
                if (!m_frame.alive(id))
                {
                    continue;
                }

                if (bById)
                {
                    if (id < m_document.elementId.size() && m_document.elementId[id].equals(token))
                    {
                        return id;
                    }

                    continue;
                }

                if (m_document.hasClass(id, token))
                {
                    return id;
                }
            }

            return InvalidNode;
        }

        ScriptNode* View::scriptNode(NodeId inId)
        {
            if (inId == InvalidNode || !m_frame.alive(inId))
            {
                return nullptr;
            }

            if (inId >= m_scriptNodes.size())
            {
                m_scriptNodes.resize(inId + 1);
            }

            if (!m_scriptNodes[inId])
            {
                m_scriptNodes[inId] = std::make_unique<ScriptNode>();

                m_scriptNodes[inId]->bind(this, inId);
            }
            else
            {
                m_scriptNodes[inId]->sync();
            }

            return m_scriptNodes[inId].get();
        }

        void View::syncScriptNodes()
        {
            for (std::unique_ptr<ScriptNode>& node : m_scriptNodes)
            {
                if (node)
                {
                    node->sync();
                }
            }
        }

        void View::setNodeText(NodeId inId, const String& inText)
        {
            if (!m_frame.alive(inId))
            {
                return;
            }

            if (inId < m_document.rawText.size())
            {
                m_document.rawText[inId] = inText;
            }

            if (inId < m_document.boundText.size())
            {
                m_document.boundText[inId] = inText;
            }

            m_frame.mark(inId, DirtyBit::Layout | DirtyBit::Paint);
        }

        void View::setNodeClassToken(NodeId inId, const String& inToken, bool bOn)
        {
            if (!m_frame.alive(inId) || inToken.isEmpty())
            {
                return;
            }

            m_document.setClassToken(inId, inToken, bOn);
            m_frame.mark(inId, DirtyBit::Style);

            if (inId < m_scriptNodes.size() && m_scriptNodes[inId])
            {
                m_scriptNodes[inId]->sync();
            }
        }

        void View::setNodeClassValue(NodeId inId, const String& inValue)
        {
            if (!m_frame.alive(inId))
            {
                return;
            }

            m_document.setAttr(inId, m_document.classKey, inValue, false);
            m_frame.mark(inId, DirtyBit::Style);
            Log::info(
                "class node %u = '%s' styleDirty %d",
                static_cast<unsigned>(inId),
                inValue.toChar(),
                (m_frame.dirty[inId] & DirtyBit::Style) != 0 ? 1 : 0
            );
        }

        bool View::consumeDisplayDirty()
        {
            const bool dirty = m_bDisplayDirty;
            m_bDisplayDirty  = false;

            return dirty;
        }

        bool View::consumeCommandsDirty()
        {
            return consumeDisplayDirty();
        }

        void View::tick(float inDelta)
        {
            onTick(inDelta);

            m_tickDelta = inDelta;

            tick();

            m_tickDelta = 0.0f;
        }

        void View::onTick(float)
        {}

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

            if (!m_ui.inputs)
            {
                return;
            }

            ViewInputQueue&   queue = *m_ui.inputs;
            std::size_t       read  = queue.read.load(std::memory_order_relaxed);
            const std::size_t write = queue.write.load(std::memory_order_acquire);

            std::size_t lastMotion = static_cast<std::size_t>(-1);

            for (std::size_t i = read; i != write; ++i)
            {
                if (queue.events[i % ViewInputQueue::CAPACITY].type == WindowEventType::MouseMotion)
                {
                    lastMotion = i;
                }
            }

            while (read != write)
            {
                if (queue.events[read % ViewInputQueue::CAPACITY].type == WindowEventType::MouseMotion &&
                    read != lastMotion)
                {
                    ++read;

                    continue;
                }

                dispatchEvent(queue.events[read % ViewInputQueue::CAPACITY]);

                ++read;
            }

            queue.read.store(read, std::memory_order_release);
        }

        static NodeId findVisibleScope(const Document& inDocument, const Frame& inFrame, NodeId inId)
        {
            for (NodeId current = inId; current != InvalidNode; current = inFrame.parent[current])
            {
                const auto found = inDocument.locals.find(current);

                if (found == inDocument.locals.end())
                {
                    continue;
                }

                if (found->second.find("bIsVisible") != found->second.end())
                {
                    return current;
                }
            }

            return InvalidNode;
        }

        void View::dismissWindow(NodeId inId)
        {
            const NodeId scope = findVisibleScope(m_document, m_frame, inId);

            if (scope == InvalidNode)
            {
                return;
            }

            m_document.locals[scope]["bIsVisible"] = "false";

            m_frame.mark(scope, DirtyBit::Bind | DirtyBit::Layout | DirtyBit::Paint);
        }

        void View::invokeHost(const String& inExpression, NodeId inId)
        {
            String expr = inExpression.trim();

            if (expr.startsWith(REFERENCE_OPENING) && expr.endsWith(REFERENCE_CLOSING))
            {
                expr = expr.getBetween(REFERENCE_OPENING, REFERENCE_CLOSING).trim();
            }

            const std::size_t open = expr.firstOf(METHOD_PARAMS_OPENING);

            if (open != String::npos)
            {
                expr = expr.substr(0, open);
            }

            expr = expr.trim();

            if (expr.isEmpty())
            {
                return;
            }

            if (expr.equals("dismiss"))
            {
                dismissWindow(inId);

                return;
            }

            if (callScript(expr))
            {
                Log::info("script '%s' ran", expr.toChar());

                return;
            }

            Log::info("script '%s' missing", expr.toChar());

            if (!m_document.hostInstance || !m_document.hostType)
            {
                return;
            }

            const ReflectionTypeInfo* type =
                ReflectionTypeRegistry::sInstance().find(*static_cast<const std::type_info*>(m_document.hostType));

            if (!type)
            {
                return;
            }

            const ReflectionTypeMethodInfo* method = type->findMethod(expr);

            if (!method)
            {
                return;
            }

            method->invoke(const_cast<void*>(m_document.hostInstance));
        }

        bool View::isHitTarget(NodeId inId) const
        {
            if (inId >= m_frame.style.size() || inId >= m_document.kind.size())
            {
                return false;
            }

            if (!m_document.attr(inId, m_document.onClickKey).isEmpty())
            {
                return true;
            }

            const Computed& style = m_frame.style[inId];

            if (style.backdropBlur > 0.0f || Color::isVisible(style.background))
            {
                return true;
            }

            return m_document.kind[inId] == Kind::Text && inId < m_document.boundText.size() &&
                   !m_document.boundText[inId].isEmpty();
        }

        NodeId View::hitTest(NodeId inId, const Vec2& inLocation) const
        {
            if (inId == InvalidNode || !m_frame.alive(inId) || m_frame.visible[inId] == 0)
            {
                return InvalidNode;
            }

            if (inId < m_frame.style.size() && m_frame.style[inId].display == Display::None)
            {
                return InvalidNode;
            }

            NodeId hit = InvalidNode;

            m_frame.eachChild(
                inId,
                [&](NodeId child)
                {
                    const NodeId childHit = hitTest(child, inLocation);

                    if (childHit == InvalidNode)
                    {
                        return;
                    }

                    if (hit == InvalidNode || (childHit < m_frame.style.size() && hit < m_frame.style.size() &&
                                               m_frame.style[childHit].zIndex >= m_frame.style[hit].zIndex))
                    {
                        hit = childHit;
                    }
                }
            );

            if (hit != InvalidNode)
            {
                return hit;
            }

            const Box& box = m_frame.box[inId];

            if (inLocation.x < box.x || inLocation.y < box.y || inLocation.x > box.x + box.w ||
                inLocation.y > box.y + box.h)
            {
                return InvalidNode;
            }

            if (!isHitTarget(inId))
            {
                return InvalidNode;
            }

            return inId;
        }

        bool View::hasAttr(NodeId inId, const String& inName) const
        {
            if (inId == InvalidNode)
            {
                return false;
            }

            return !m_document.attr(inId, inName).isEmpty();
        }

        NodeId View::hovered() const
        {
            return m_hovered;
        }

        bool View::isTagHovered(const String& inTag) const
        {
            if (hasChildren())
            {
                for (Component* current = m_ui.hovered; current != nullptr;
                     current            = current->isRoot() ? nullptr : current->getParent())
                {
                    if (!current->getTag().equals(inTag))
                    {
                        continue;
                    }

                    return !current->getAttribute(Component::ON_HOVER_ATTRIBUTE_NAME).isEmpty();
                }

                return false;
            }

            for (NodeId current = m_hovered; current != InvalidNode; current = m_frame.parent[current])
            {
                if (current >= m_document.tag.size() || !m_document.tag[current].equals(inTag))
                {
                    continue;
                }

                return hasAttr(current, "onHover");
            }

            return false;
        }

        Bounds2D View::boundsOf(const String& inTag) const
        {
            Bounds2D result;

            if (hasChildren())
            {
                Component*              best = nullptr;
                std::vector<Component*> stack;

                stack.push_back(const_cast<View*>(this));

                while (!stack.empty())
                {
                    Component* node = stack.back();

                    stack.pop_back();

                    if (!node)
                    {
                        continue;
                    }

                    if (node->getTag().equals(inTag))
                    {
                        if (!node->getAttribute(Component::ON_HOVER_ATTRIBUTE_NAME).isEmpty())
                        {
                            return node->getDrawBounds();
                        }

                        if (!best)
                        {
                            best = node;
                        }
                    }

                    const std::vector<Component*>& children = node->getChildren();

                    for (auto it = children.rbegin(); it != children.rend(); ++it)
                    {
                        stack.push_back(*it);
                    }
                }

                return best ? best->getDrawBounds() : result;
            }

            NodeId best = InvalidNode;

            for (NodeId id = 1; id < m_frame.size(); ++id)
            {
                if (!m_frame.alive(id) || id >= m_document.tag.size() || !m_document.tag[id].equals(inTag))
                {
                    continue;
                }

                if (hasAttr(id, "onHover"))
                {
                    best = id;

                    break;
                }

                if (best == InvalidNode)
                {
                    best = id;
                }
            }

            if (best == InvalidNode || best >= m_frame.box.size())
            {
                return result;
            }

            const Box& box = m_frame.box[best];

            result.set(box.y, box.x, box.y + box.h, box.x + box.w);

            return result;
        }

        Component* View::getHitAt(const Vec2& inLocation) const
        {
            return hasChildren() ? Container::getHitAt(inLocation) : nullptr;
        }

        void View::focusOn(Component* inComponent)
        {
            if (m_ui.focused == inComponent)
            {
                return;
            }

            if (m_ui.focused)
            {
                m_ui.focused->setFocused(false);
                m_ui.focused->blur();
            }

            m_ui.focused = inComponent;

            if (!inComponent)
            {
                return;
            }

            inComponent->setFocused(true);
            inComponent->focus();
        }

        void View::post(const WindowEvent& inEvent)
        {
            enqueueEvent(inEvent);
        }

        void View::handleDocumentEvent(const WindowEvent& inEvent)
        {
            if (!inEvent.data || m_root == InvalidNode)
            {
                return;
            }

            if (inEvent.type == WindowEventType::MouseMotion)
            {
                const auto& event     = *static_cast<const Input::MouseMotionEvent*>(inEvent.data);
                m_pointer             = event.location;
                const NodeId previous = m_hovered;
                m_hovered             = hitTest(m_root, m_pointer);

                if (previous != m_hovered)
                {
                    auto markChain = [&](NodeId inId)
                    {
                        for (NodeId id = inId; id != InvalidNode; id = m_frame.parent[id])
                        {
                            m_frame.mark(id, DirtyBit::Style);
                        }
                    };

                    markChain(previous);
                    markChain(m_hovered);
                }

                return;
            }

            if (inEvent.type != WindowEventType::MouseButtonDown)
            {
                return;
            }

            const auto& event = *static_cast<const Input::MouseButtonEvent*>(inEvent.data);

            if (event.button != Input::MouseButton::Left)
            {
                return;
            }

            const NodeId hit = hitTest(m_root, event.location);
            m_hovered        = hit;

            Log::info(
                "click hit %u tag '%s' class '%s' at %.1f %.1f",
                static_cast<unsigned>(hit),
                hit != InvalidNode && hit < m_document.tag.size() ? m_document.tag[hit].toChar() : "",
                hit != InvalidNode && hit < m_document.className.size() ? m_document.className[hit].toChar() : "",
                event.location.x,
                event.location.y
            );

            if (hit == InvalidNode)
            {
                return;
            }

            for (NodeId current = hit; current != InvalidNode; current = m_frame.parent[current])
            {
                const String onClick = m_document.attr(current, m_document.onClickKey);

                if (onClick.isEmpty())
                {
                    continue;
                }

                Log::info("click invoke '%s' on node %u", onClick.toChar(), static_cast<unsigned>(current));
                invokeHost(onClick, current);

                return;
            }

            Log::info("click no onClick handler");
        }

        void View::enqueueFromScene(const Script::Event& inEvent)
        {
            m_scriptState.fromScene.push(inEvent);
        }

        void View::setAdvanceTicks(bool bInAdvanceTicks)
        {
            m_bAdvanceTicks = bInAdvanceTicks;
        }

        WindowCursor View::getPointer() const
        {
            if (hasChildren())
            {
                for (Component* node = m_ui.hovered; node != nullptr;
                     node            = node->isRoot() ? nullptr : node->getParent())
                {
                    const WindowCursor cursor = node->getStyle().cursor.get();

                    if (cursor != WindowCursor::Default)
                    {
                        return cursor;
                    }
                }

                return m_ui.pointer.load(std::memory_order_relaxed);
            }

            for (NodeId id = m_hovered; id != InvalidNode; id = m_frame.parent[id])
            {
                if (id >= m_frame.style.size())
                {
                    continue;
                }

                if (m_frame.style[id].cursor != WindowCursor::Default)
                {
                    return m_frame.style[id].cursor;
                }
            }

            return WindowCursor::Default;
        }

        const Vec2& View::getCursor() const
        {
            return m_pointer;
        }

        void View::addRoute(const Route& inRoute)
        {
            m_routes.push_back(inRoute);
        }

        void View::navigate(const String& inPath)
        {
            m_route = inPath;

            rebuildRoutes();

            if (hasChildren())
            {
                markStyleDirtySubtree();
                markLayoutDirtySubtree();
            }

            if (m_root != InvalidNode)
            {
                m_frame.mark(m_root, DirtyBit::All);
            }
        }

        const String& View::getRoute() const
        {
            return m_route;
        }

        const Route* View::findRoute(const String& inPath) const
        {
            for (const Route& route : m_routes)
            {
                if (route.path.equals(inPath))
                {
                    return &route;
                }
            }

            return nullptr;
        }

        void View::rebuildRoutes()
        {
            if (hasChildren() || m_root == InvalidNode || m_route.isEmpty())
            {
                return;
            }

            const Route* route = nullptr;

            for (const Route& entry : m_routes)
            {
                if (entry.path.equals(m_route))
                {
                    route = &entry;

                    break;
                }
            }

            if (!route || route->file.isEmpty())
            {
                return;
            }

            XmlDocument xml;
            try
            {
                xml = Xml::load(route->file);
            }
            catch (const std::exception&)
            {
                return;
            }

            const std::uint32_t live = m_frame.size();

            for (NodeId id = 1; id < live; ++id)
            {
                if (!m_frame.alive(id) || !m_document.tag[id].equals("RouterView"))
                {
                    continue;
                }

                NodeId child = m_frame.firstChild[id];
                while (child != InvalidNode)
                {
                    const NodeId next = m_frame.nextSibling[child];

                    m_document.destroyTree(m_frame, child);

                    child = next;
                }

                const std::size_t extraStart = m_document.extraDecals.size();

                instantiate(m_document, m_frame, compileTemplate(xml.getFirstChild()), id, false);
                mergeDecal(route->file.withExtension(Style::EXTENSION));

                for (std::size_t extra = extraStart; extra < m_document.extraDecals.size(); ++extra)
                {
                    mergeDecal(m_document.extraDecals[extra]);
                }
            }
        }

        void View::build(const XmlNode& inRoot, const FileSystem::Path& inDecal)
        {
            if (!inRoot || !inRoot.isElement())
            {
                return;
            }

            parse(inRoot);

            if (!inDecal.isEmpty())
            {
                importStyleFile(inDecal);
            }

            {
                Scope scope(this);

                addChildren(getSource());
            }

            if (m_frame.viewport.x > 0.0f && m_frame.viewport.y > 0.0f)
            {
                Container::setSize(m_frame.viewport);
            }

            markStyleDirtySubtree();
            markLayoutDirtySubtree();

            m_bDisplayDirty = true;
        }

        void View::enqueueEvent(const WindowEvent& inEvent)
        {
            if (!m_ui.inputs)
            {
                return;
            }

            ViewInputQueueEvent stored;
            stored.type = inEvent.type;

            if (inEvent.data)
            {
                switch (inEvent.type)
                {
                case WindowEventType::MouseMotion:
                    stored.motion = *static_cast<const Input::MouseMotionEvent*>(inEvent.data);

                    m_pointer = stored.motion.location;

                    break;

                case WindowEventType::MouseButtonDown:
                case WindowEventType::MouseButtonUp:
                    stored.button = *static_cast<const Input::MouseButtonEvent*>(inEvent.data);

                    m_pointer = stored.button.location;

                    break;
                case WindowEventType::MouseWheel:
                    stored.wheel = *static_cast<const Input::MouseWheelEvent*>(inEvent.data);

                    break;

                case WindowEventType::KeyDown:
                case WindowEventType::KeyUp:
                    stored.keyboard = *static_cast<const Input::KeyboardEvent*>(inEvent.data);

                    break;

                case WindowEventType::TextInput:
                    stored.text = *static_cast<const Input::TextEvent*>(inEvent.data);

                    break;

                default:
                    break;
                }
            }

            ViewInputQueue&   queue = *m_ui.inputs;
            const std::size_t write = queue.write.load(std::memory_order_relaxed);
            const std::size_t read  = queue.read.load(std::memory_order_acquire);

            if (stored.type == WindowEventType::MouseMotion && write > read + 1)
            {
                ViewInputQueueEvent& last = queue.events[(write - 1) % ViewInputQueue::CAPACITY];

                if (last.type == WindowEventType::MouseMotion)
                {
                    last = stored;

                    return;
                }
            }

            if ((write - read) >= ViewInputQueue::CAPACITY)
            {
                return;
            }

            queue.events[write % ViewInputQueue::CAPACITY] = stored;

            queue.write.store(write + 1, std::memory_order_release);
        }

        void View::dispatchEvent(const ViewInputQueueEvent& inEvent)
        {
            WindowEvent event;
            event.type = inEvent.type;

            switch (inEvent.type)
            {
            case WindowEventType::MouseMotion:
                event.data = const_cast<Input::MouseMotionEvent*>(&inEvent.motion);

                m_pointer = inEvent.motion.location;

                break;

            case WindowEventType::MouseButtonDown:
            case WindowEventType::MouseButtonUp:
                event.data = const_cast<Input::MouseButtonEvent*>(&inEvent.button);

                m_pointer = inEvent.button.location;

                break;

            case WindowEventType::MouseWheel:
                event.data = const_cast<Input::MouseWheelEvent*>(&inEvent.wheel);

                break;

            case WindowEventType::KeyDown:
            case WindowEventType::KeyUp:
                event.data = const_cast<Input::KeyboardEvent*>(&inEvent.keyboard);

                break;

            case WindowEventType::TextInput:
                event.data = const_cast<Input::TextEvent*>(&inEvent.text);

                break;

            default:
                event.data = nullptr;

                break;
            }

            if (!hasChildren())
            {
                handleDocumentEvent(event);

                return;
            }

            if (inEvent.type == WindowEventType::MouseMotion)
            {
                Component* hit = Container::getHitAt(m_pointer);

                if (hit != m_ui.hovered)
                {
                    if (m_ui.hovered)
                    {
                        m_ui.hovered->setHovered(false);
                    }

                    m_ui.hovered = hit;

                    if (m_ui.hovered)
                    {
                        m_ui.hovered->setHovered(true);
                    }
                }

                bubbleEvent(event, hit);

                return;
            }

            if (inEvent.type == WindowEventType::MouseButtonDown)
            {
                Component* hit     = Container::getHitAt(m_pointer);
                const bool bIsLeft = inEvent.button.button == Input::MouseButton::Left;

                if (bIsLeft)
                {
                    if (hit && hit->isFocusable())
                    {
                        focusOn(hit);
                    }

                    if (!hit)
                    {
                        focusOn(nullptr);
                    }

                    if (hit)
                    {
                        hit->click();
                    }
                }

                bubbleEvent(event, hit);

                return;
            }

            if (m_ui.focused && m_ui.focused->onEvent(event))
            {
                return;
            }

            if (bubbleEvent(event, m_pointer))
            {
                return;
            }

            broadcastEvent(event);
        }

        void View::tick()
        {
            if (hasChildren())
            {
                if (m_frame.viewport.x > 0.0f && m_frame.viewport.y > 0.0f &&
                    !(Container::getSize() == m_frame.viewport))
                {
                    Container::setSize(m_frame.viewport);

                    markLayoutDirty();
                }

                Container::tick(m_bAdvanceTicks ? m_tickDelta : 0.0f);

                ComponentPaintContext context;

                paint(context);

                if (Container::consumeCommandsDirty())
                {
                    m_bDisplayDirty = true;
                }

                return;
            }

            if (m_root == InvalidNode)
            {
                return;
            }

            if (m_script)
            {
                m_script->tick(m_tickDelta);
            }

            tickGraftedHosts();

            const Chicane::Box::FontFamily* family = nullptr;

            if (m_box)
            {
                const Chicane::Box::Font* font = m_box->findFont("Lexend", 400.0f);

                if (!font)
                {
                    font = m_box->load<Chicane::Box::Font>(Chicane::Box::Font::DEFAULT_SOURCE);
                }

                if (font)
                {
                    family = &font->getData();
                }
            }

            if (m_frame.hovered != m_hovered)
            {
                auto markChain = [&](NodeId inId)
                {
                    for (NodeId id = inId; id != InvalidNode; id = m_frame.parent[id])
                    {
                        m_frame.mark(id, DirtyBit::Style);
                    }
                };

                markChain(m_frame.hovered);
                markChain(m_hovered);

                m_frame.hovered = m_hovered;
            }

            bind(m_document, m_frame, m_root);
            syncScriptNodes();
            restyle(m_document, m_frame, m_program, m_root);

            const NodeId victory = findNode(".victory");

            if (victory != InvalidNode && victory < m_frame.style.size())
            {
                static String   s_lastVictoryClass;
                static unsigned s_lastVictoryDisplay = 0xFFFFFFFFu;
                const unsigned  display              = static_cast<unsigned>(m_frame.style[victory].display);

                if (!(m_document.className[victory] == s_lastVictoryClass) || display != s_lastVictoryDisplay)
                {
                    Log::info(
                        "after restyle victory class '%s' display %u dirty %u",
                        m_document.className[victory].toChar(),
                        display,
                        static_cast<unsigned>(m_frame.dirty[victory])
                    );

                    s_lastVictoryClass = m_document.className[victory];

                    s_lastVictoryDisplay = display;
                }
            }

            animate(m_frame, m_program, m_root, m_tickDelta);
            layout(m_document, m_frame, m_root, family);

            if ((m_frame.dirty[m_root] & (DirtyBit::Paint | DirtyBit::PaintDesc)) != 0 || m_frame.bDisplayMutated)
            {
                if (Grid::paint(m_document, m_frame, m_root))
                {
                    m_bDisplayDirty = true;
                }
            }
        }

        NodeId View::root() const
        {
            return m_root;
        }

        Node View::node(NodeId inId)
        {
            return m_document.handle(inId);
        }

        Document& View::document()
        {
            return m_document;
        }

        const Document& View::document() const
        {
            return m_document;
        }

        const Frame& View::frame() const
        {
            return m_frame;
        }

        const DisplayList& View::display() const
        {
            return m_frame.display;
        }

        const Program& View::program() const
        {
            return m_program;
        }

        const String& View::flag() const
        {
            return m_document.flagSource;
        }

        View* asView(const Component* inComponent)
        {
            for (const Component* node = inComponent; node != nullptr;)
            {
                if (const View* view = dynamic_cast<const View*>(node))
                {
                    return const_cast<View*>(view);
                }

                if (node->isRoot())
                {
                    break;
                }

                node = node->getParent();
            }

            return nullptr;
        }
    }
}
