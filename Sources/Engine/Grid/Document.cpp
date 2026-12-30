#include "Chicane/Grid/Document.hpp"

#include "Chicane/Core/Reflection/Type/Field/Acessor.hpp"
#include "Chicane/Grid.hpp"
#include "Chicane/Core/Reflection/Type/Info.hpp"
#include "Chicane/Core/Reflection/Type/Registry.hpp"
#include "Chicane/Grid/Component.hpp"

namespace Chicane
{
    namespace Grid
    {
        std::unordered_map<String, Factory>& Document::factories()
        {
            static std::unordered_map<String, Factory> result;

            return result;
        }

        std::unordered_map<String, Include>& Document::includes()
        {
            static std::unordered_map<String, Include> result;

            return result;
        }

        void Document::registerType(const String& inTag, Factory inFactory)
        {
            factories()[inTag] = inFactory;
        }

        void Document::registerInclude(
            const String& inTag, const FileSystem::Path& inGrid, const FileSystem::Path& inDecal
        )
        {
            Include& include = includes()[inTag];

            if (!inGrid.isEmpty())
            {
                include.grid      = inGrid;
                include.gridXml   = String();
                include.bCompiled = false;
            }

            if (!inDecal.isEmpty())
            {
                include.decal = inDecal;
            }
        }

        void Document::registerIncludeSource(const String& inTag, const String& inGridXml)
        {
            Include include;
            include.gridXml   = inGridXml;
            include.bCompiled = false;

            includes()[inTag] = std::move(include);
        }

        const Include* Document::findInclude(const String& inTag)
        {
            return findIncludeMut(inTag);
        }

        Include* Document::findIncludeMut(const String& inTag)
        {
            const auto found = includes().find(inTag);

            if (found == includes().end())
            {
                return nullptr;
            }

            return &found->second;
        }

        Document::Document()
        {
            m_keys.push_back(String());

            idKey      = intern(ID_ATTRIBUTE);
            classKey   = intern(CLASS_ATTRIBUTE);
            styleKey   = intern(STYLE_ATTRIBUTE);
            isOpenKey  = intern("isOpen");
            onClickKey = intern("onClick");
            targetKey  = intern("target");

            reset();
        }

        void Document::reset()
        {
            for (Component* host : hosts)
            {
                delete host;
            }

            kind.clear();
            tag.clear();
            elementId.clear();
            className.clear();
            rawAttrs.clear();
            boundAttrs.clear();
            rawText.clear();
            boundText.clear();
            dirIf.clear();
            glyphs.clear();
            watches.clear();
            grafted.clear();
            hosts.clear();
            watchNodes.clear();
            repeats.clear();
            locals.clear();
            properties.clear();
            lists.clear();

            flagSource   = String();
            hostInstance = nullptr;
            hostType     = nullptr;

            extraDecals.clear();
            grow(1);
        }

        void Document::grow(std::uint32_t inSize)
        {
            kind.resize(inSize, Kind::Element);
            tag.resize(inSize);
            elementId.resize(inSize);
            className.resize(inSize);
            rawAttrs.resize(inSize);
            boundAttrs.resize(inSize);
            rawText.resize(inSize);
            boundText.resize(inSize);
            dirIf.resize(inSize);
            glyphs.resize(inSize);
            watches.resize(inSize);
            grafted.resize(inSize, 0);
            hosts.resize(inSize, nullptr);
        }

        void Document::resetNode(NodeId inId)
        {
            kind[inId]      = Kind::Element;
            tag[inId]       = String();
            elementId[inId] = String();
            className[inId] = String();
            rawAttrs[inId].clear();
            boundAttrs[inId].clear();
            rawText[inId]   = String();
            boundText[inId] = String();
            dirIf[inId]     = String();
            glyphs[inId]    = GlyphRun();
            watches[inId].clear();
            grafted[inId] = 0;

            if (inId < hosts.size())
            {
                delete hosts[inId];

                hosts[inId] = nullptr;
            }

            repeats.erase(inId);
            locals.erase(inId);
        }

        NodeId Document::create(Frame& outFrame, const String& inTag)
        {
            const NodeId id = outFrame.alloc();

            grow(outFrame.size());
            resetNode(id);

            tag[id] = inTag;

            if (inTag.equals("Text"))
            {
                kind[id] = Kind::Text;
            }

            applyFactory(id);

            return id;
        }

        void Document::destroyTree(Frame& outFrame, NodeId inId)
        {
            if (!outFrame.alive(inId))
            {
                return;
            }

            std::vector<NodeId> pending = {inId};
            std::vector<NodeId> order;
            while (!pending.empty())
            {
                const NodeId current = pending.back();

                pending.pop_back();
                order.push_back(current);
                outFrame.eachChild(current, [&](NodeId child) { pending.push_back(child); });
            }

            for (NodeId node : order)
            {
                resetNode(node);
            }

            outFrame.destroyTree(inId);
        }

        void Document::applyFactory(NodeId inId)
        {
            const auto found = factories().find(tag[inId]);

            if (found == factories().end() || !found->second)
            {
                return;
            }

            found->second(*this, inId);
        }

        Node Document::handle(NodeId inId)
        {
            return Node(this, inId);
        }

        String Document::lookup(NodeId inId, const String& inKey, const Frame& inFrame) const
        {
            const std::size_t split = inKey.find(".");
            const String      head  = split == String::npos ? inKey : inKey.substr(0, split);
            const String      tail  = split == String::npos ? String() : inKey.substr(split + 1);

            for (NodeId current = inId; current != InvalidNode; current = inFrame.parent[current])
            {
                const auto local = locals.find(current);

                if (local == locals.end())
                {
                    continue;
                }

                const auto value = local->second.find(inKey);

                if (value != local->second.end())
                {
                    return value->second;
                }

                if (!tail.isEmpty() && local->second.find(head) != local->second.end())
                {
                    const auto nested = local->second.find(tail);

                    if (nested != local->second.end())
                    {
                        return nested->second;
                    }
                }
            }

            for (NodeId current = inId; current != InvalidNode; current = inFrame.parent[current])
            {
                const String attribute = attr(current, inKey);

                if (!attribute.isEmpty() && !attribute.contains(REFERENCE_VALUE_OPENING))
                {
                    return attribute;
                }
            }

            const auto property = properties.find(inKey);

            if (property != properties.end())
            {
                return property->second;
            }

            for (NodeId current = inId; current != InvalidNode; current = inFrame.parent[current])
            {
                if (current >= hosts.size() || !hosts[current])
                {
                    continue;
                }

                const ReflectionTypeInfo* type = ReflectionTypeRegistry::sInstance().find(typeid(*hosts[current]));

                if (!type)
                {
                    continue;
                }

                const ReflectionFieldAccessor accessor = type->resolve(inKey);

                if (accessor.isValid())
                {
                    return accessor.toString(hosts[current]);
                }
            }

            if (hostInstance && hostType)
            {
                const ReflectionTypeInfo* type =
                    ReflectionTypeRegistry::sInstance().find(*static_cast<const std::type_info*>(hostType));

                if (type)
                {
                    const ReflectionFieldAccessor accessor = type->resolve(inKey);

                    if (accessor.isValid())
                    {
                        return accessor.toString(hostInstance);
                    }
                }
            }

            return String();
        }

        const std::vector<String>* Document::list(const String& inKey) const
        {
            const auto found = lists.find(inKey);

            if (found == lists.end())
            {
                return nullptr;
            }

            return &found->second;
        }

        void Document::set(const String& inKey, const String& inValue)
        {
            properties[inKey] = inValue;
        }

        void Document::setList(const String& inKey, const std::vector<String>& inValues)
        {
            lists[inKey] = inValues;
        }

        void Document::bindHost(const void* inInstance, const std::type_info& inType)
        {
            hostInstance = inInstance;
            hostType     = &inType;
        }

        AttrKey Document::intern(const String& inName)
        {
            if (inName.isEmpty())
            {
                return 0;
            }

            const auto found = m_names.find(inName);

            if (found != m_names.end())
            {
                return found->second;
            }

            const AttrKey key = static_cast<AttrKey>(m_keys.size());

            m_keys.push_back(inName);

            m_names[inName] = key;

            return key;
        }

        AttrKey Document::findKey(const String& inName) const
        {
            const auto found = m_names.find(inName);

            if (found == m_names.end())
            {
                return 0;
            }

            return found->second;
        }

        const String& Document::keyName(AttrKey inKey) const
        {
            if (inKey >= m_keys.size())
            {
                return String::sEmpty();
            }

            return m_keys[inKey];
        }

        const Attr* Document::findAttr(const std::vector<Attr>& inList, AttrKey inKey)
        {
            for (const Attr& attr : inList)
            {
                if (attr.key == inKey)
                {
                    return &attr;
                }
            }

            return nullptr;
        }

        Attr* Document::findAttr(std::vector<Attr>& inList, AttrKey inKey)
        {
            for (Attr& attr : inList)
            {
                if (attr.key == inKey)
                {
                    return &attr;
                }
            }

            return nullptr;
        }

        String Document::attr(NodeId inId, const String& inName) const
        {
            return attr(inId, findKey(inName));
        }

        String Document::attr(NodeId inId, AttrKey inKey) const
        {
            if (inKey == 0 || inId >= boundAttrs.size())
            {
                return String();
            }

            if (const Attr* bound = findAttr(boundAttrs[inId], inKey))
            {
                return bound->value;
            }

            if (inId < rawAttrs.size())
            {
                if (const Attr* raw = findAttr(rawAttrs[inId], inKey))
                {
                    return raw->value;
                }
            }

            return String();
        }

        void Document::setAttr(NodeId inId, AttrKey inKey, const String& inValue, bool bRaw)
        {
            if (inKey == 0 || inId >= boundAttrs.size())
            {
                return;
            }

            auto write = [&](std::vector<Attr>& ioList)
            {
                if (Attr* found = findAttr(ioList, inKey))
                {
                    found->value = inValue;

                    return;
                }

                ioList.push_back(Attr{inKey, inValue});
            };

            write(boundAttrs[inId]);

            if (bRaw)
            {
                write(rawAttrs[inId]);
            }

            if (inKey == classKey)
            {
                className[inId] = inValue;
            }

            if (inKey == idKey)
            {
                elementId[inId] = inValue;
            }
        }

        void Document::assignAttrs(NodeId inId, const std::unordered_map<String, String>& inAttrs)
        {
            rawAttrs[inId].clear();
            boundAttrs[inId].clear();
            className[inId] = String();
            elementId[inId] = String();

            rawAttrs[inId].reserve(inAttrs.size());
            boundAttrs[inId].reserve(inAttrs.size());

            for (const auto& pair : inAttrs)
            {
                const AttrKey key = intern(pair.first);
                rawAttrs[inId].push_back(Attr{key, pair.second});
                boundAttrs[inId].push_back(Attr{key, pair.second});

                if (key == classKey)
                {
                    className[inId] = pair.second;
                }

                if (key == idKey)
                {
                    elementId[inId] = pair.second;
                }
            }
        }

        void Document::addWatch(NodeId inId, WatchSlot inSlot, AttrKey inKey, const String& inSource)
        {
            if (inId >= watches.size())
            {
                return;
            }

            if (watches[inId].empty())
            {
                watchNodes.push_back(inId);
            }

            watches[inId].push_back(Watch{inSlot, inKey, inSource});
        }

        bool Document::hasClass(NodeId inId, const String& inClass) const
        {
            if (inId >= className.size() || inClass.isEmpty())
            {
                return false;
            }

            const std::vector<String> parts = className[inId].split(Style::CLASS_SEPARATOR);

            for (const String& part : parts)
            {
                if (part.trim().equals(inClass))
                {
                    return true;
                }
            }

            return false;
        }

        void Document::setClassToken(NodeId inId, const String& inToken, bool bOn)
        {
            if (inId >= className.size() || inToken.isEmpty())
            {
                return;
            }

            const bool bHas = hasClass(inId, inToken);

            if (bHas == bOn)
            {
                return;
            }

            String                    next;
            const std::vector<String> parts = className[inId].split(Style::CLASS_SEPARATOR);

            for (const String& part : parts)
            {
                const String trimmed = part.trim();

                if (trimmed.isEmpty() || trimmed.equals(inToken))
                {
                    continue;
                }

                if (!next.isEmpty())
                {
                    next.append(" ");
                }

                next.append(trimmed);
            }

            if (bOn)
            {
                if (!next.isEmpty())
                {
                    next.append(" ");
                }

                next.append(inToken);
            }

            setAttr(inId, classKey, next, false);
        }
    }
}
