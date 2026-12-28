#include "Chicane/Grid/Bind.hpp"

#include <string>

#include "Chicane/Core/Log.hpp"
#include "Chicane/Core/Reflection/Type/Info.hpp"
#include "Chicane/Core/Reflection/Type/Registry.hpp"

#include "Chicane/Grid/Compiler.hpp"

namespace Chicane
{
    namespace Grid
    {
        static bool isTruthy(const String& inValue)
        {
            const String value = inValue.trim().toLower();
            if (value.isEmpty() || value.equals("false", "0", "none", "null"))
            {
                return false;
            }

            return true;
        }

        String resolve(const Document& inDocument, const Frame& inFrame, NodeId inId, const String& inSource)
        {
            const std::string& source = inSource.toStandard();
            std::string        result;
            result.reserve(source.size());

            std::size_t cursor = 0;
            while (cursor < source.size())
            {
                const std::size_t open = source.find("{{", cursor);
                if (open == std::string::npos)
                {
                    result.append(source, cursor, std::string::npos);
                    break;
                }

                result.append(source, cursor, open - cursor);

                const std::size_t close = source.find("}}", open + 2);
                if (close == std::string::npos)
                {
                    result.append(source, open, std::string::npos);
                    break;
                }

                const String expr = String(source.substr(open + 2, close - (open + 2))).trim();
                result += inDocument.lookup(inId, expr, inFrame).toStandard();
                cursor  = close + 2;
            }

            return String(result);
        }

        static const ReflectionTypeInfo* hostType(const Document& inDocument)
        {
            if (!inDocument.hostInstance || !inDocument.hostType)
            {
                return nullptr;
            }

            return ReflectionTypeRegistry::sInstance().find(
                *static_cast<const std::type_info*>(inDocument.hostType)
            );
        }

        static ReflectionFieldAccessor hostCollection(const Document& inDocument, const String& inKey)
        {
            const ReflectionTypeInfo* type = hostType(inDocument);
            if (!type)
            {
                return {};
            }

            const ReflectionFieldAccessor accessor = type->resolve(inKey);
            if (!accessor.isValid() || !accessor.bIsIterable)
            {
                return {};
            }

            return accessor;
        }

        struct HostList
        {
            ReflectionFieldAccessor accessor;
            const void*             instance = nullptr;
        };

        static HostList findCollection(const Document& inDocument, const String& inKey)
        {
            const ReflectionFieldAccessor accessor = hostCollection(inDocument, inKey);
            if (!accessor.isValid())
            {
                return {};
            }

            HostList list;
            list.accessor = accessor;
            list.instance = inDocument.hostInstance;
            return list;
        }

        static bool bindHostElement(
            Document&                      outDocument,
            NodeId                         inId,
            const String&                  inVariable,
            const ReflectionFieldAccessor& inCollection,
            const void*                    inOwner,
            std::size_t                    inIndex
        )
        {
            const ReflectionFieldAccessor element = inCollection.getElement(inOwner, inIndex);
            bool          bChanged = false;
            String&       local    = outDocument.locals[inId][inVariable];
            const String  next     = element.toString(inOwner);
            if (!(local == next))
            {
                local    = next;
                bChanged = true;
            }

            if (!element.typeIndex.has_value())
            {
                return bChanged;
            }

            const ReflectionTypeInfo* type = ReflectionTypeRegistry::sInstance().find(
                element.typeIndex.value()
            );
            if (!type)
            {
                return bChanged;
            }

            const void* instance = element.boundInstance != nullptr ? element.boundInstance : inOwner;
            for (const ReflectionFieldInfo& field : type->fields)
            {
                const ReflectionFieldAccessor accessor = type->resolve(field.getName());
                if (!accessor.isValid())
                {
                    continue;
                }

                String&      slot     = outDocument.locals[inId][field.getName()];
                const String fieldVal = accessor.toString(instance);
                if (!(slot == fieldVal))
                {
                    slot     = fieldVal;
                    bChanged = true;
                }
            }

            return bChanged;
        }

        static void syncRepeat(Document& outDocument, Frame& outFrame, NodeId inId)
        {
            auto found = outDocument.repeats.find(inId);
            if (found == outDocument.repeats.end())
            {
                return;
            }

            Repeat&      repeat     = found->second;
            const String collection = resolve(outDocument, outFrame, inId, repeat.collection);
            const String key        = collection.isEmpty() ? repeat.collection : collection;
            const std::vector<String>* list = outDocument.list(key);
            const HostList hostList = list ? HostList() : findCollection(outDocument, key);
            const Log::List logs = (!list && !hostList.accessor.isValid() && key.equals("logs"))
                                       ? Log::getLogs()
                                       : Log::List();
            const std::size_t count = list ? list->size()
                                           : (hostList.accessor.isValid()
                                                  ? hostList.accessor.getSize(hostList.instance)
                                                  : logs.size());

            bool bStructural = false;
            while (repeat.instances.size() > count)
            {
                const NodeId instance = repeat.instances.back();
                repeat.instances.pop_back();
                outDocument.destroyTree(outFrame, instance);
                bStructural = true;
            }

            while (repeat.instances.size() < count)
            {
                const NodeId instance = instantiate(
                    outDocument,
                    outFrame,
                    repeat.proto,
                    inId,
                    true
                );
                repeat.instances.push_back(instance);
                bStructural = true;
            }

            if (bStructural)
            {
                outFrame.mark(inId, DirtyBit::Layout | DirtyBit::Paint);
            }

            if (!list && !hostList.accessor.isValid() && logs.empty())
            {
                return;
            }

            for (std::size_t index = 0; index < repeat.instances.size(); ++index)
            {
                const NodeId instance = repeat.instances[index];
                bool         bChanged = false;
                if (list)
                {
                    String& local = outDocument.locals[instance][repeat.variable];
                    if (!(local == list->at(index)))
                    {
                        local    = list->at(index);
                        bChanged = true;
                    }
                }
                else if (hostList.accessor.isValid())
                {
                    bChanged = bindHostElement(
                        outDocument,
                        instance,
                        repeat.variable,
                        hostList.accessor,
                        hostList.instance,
                        index
                    );
                }
                else
                {
                    const Log::Entry& entry = logs[index];
                    auto&             local = outDocument.locals[instance];
                    if (!(local["text"] == entry.text))
                    {
                        local["text"] = entry.text;
                        bChanged      = true;
                    }
                    if (!(local["color"] == entry.color))
                    {
                        local["color"] = entry.color;
                        bChanged       = true;
                    }
                    local[repeat.variable] = entry.text;
                }

                if (bChanged)
                {
                    outFrame.mark(
                        instance,
                        DirtyBit::Bind | DirtyBit::Style | DirtyBit::Layout | DirtyBit::Paint
                    );
                }
            }
        }

        static void refreshVisible(Document& outDocument, Frame& outFrame, NodeId inId)
        {
            bool bVisible = true;
            if (!outDocument.dirIf[inId].isEmpty())
            {
                bVisible = isTruthy(resolve(outDocument, outFrame, inId, outDocument.dirIf[inId]));
            }

            const String isOpen = outDocument.attr(inId, outDocument.isOpenKey);
            if (!isOpen.isEmpty() && !isTruthy(isOpen))
            {
                bVisible = false;
            }

            const std::uint8_t next = bVisible ? 1 : 0;
            if (outFrame.visible[inId] == next)
            {
                return;
            }

            outFrame.visible[inId] = next;
            outFrame.mark(inId, DirtyBit::Layout | DirtyBit::Paint);
        }

        static String watchExpr(const String& inSource)
        {
            const String value = inSource.trim();
            if (value.startsWith(REFERENCE_OPENING) && value.endsWith(REFERENCE_CLOSING))
            {
                return value.getBetween(REFERENCE_OPENING, REFERENCE_CLOSING).trim();
            }

            return value;
        }

        static bool unpackHostObject(Document& outDocument, NodeId inId, const String& inExpr)
        {
            const ReflectionTypeInfo* type = hostType(outDocument);
            if (!type || !outDocument.hostInstance || inExpr.isEmpty() || inExpr.contains("("))
            {
                return false;
            }

            const ReflectionFieldAccessor object = type->resolve(inExpr);
            if (!object.isValid() || !object.typeIndex.has_value())
            {
                return false;
            }

            const ReflectionTypeInfo* nested =
                ReflectionTypeRegistry::sInstance().find(object.typeIndex.value());
            if (!nested || nested->fields.empty())
            {
                return false;
            }

            const void* instance = object.address(outDocument.hostInstance);
            if (!instance)
            {
                return false;
            }

            bool bChanged = false;
            for (const ReflectionFieldInfo& field : nested->fields)
            {
                const ReflectionFieldAccessor leaf = nested->resolve(field.getName());
                if (!leaf.isValid())
                {
                    continue;
                }

                String&      slot = outDocument.locals[inId][field.getName()];
                const String next = leaf.toString(instance);
                if (!(slot == next))
                {
                    slot     = next;
                    bChanged = true;
                }
            }

            return bChanged;
        }

        static void applyWatch(Document& outDocument, Frame& outFrame, NodeId inId, const Watch& inWatch)
        {
            const String next = resolve(outDocument, outFrame, inId, inWatch.source);
            switch (inWatch.slot)
            {
            case WatchSlot::Text:
                if (outDocument.boundText[inId] == next)
                {
                    return;
                }

                outDocument.boundText[inId] = next;
                outFrame.mark(inId, DirtyBit::Paint | DirtyBit::Layout);
                return;

            case WatchSlot::Class:
                if (outDocument.className[inId] == next)
                {
                    return;
                }

                outDocument.setAttr(inId, outDocument.classKey, next, false);
                outFrame.mark(inId, DirtyBit::Style);
                return;

            case WatchSlot::Attr: {
                if (unpackHostObject(outDocument, inId, watchExpr(inWatch.source)))
                {
                    outFrame.mark(inId, DirtyBit::Style);
                }

                if (outDocument.attr(inId, inWatch.key) == next)
                {
                    return;
                }

                outDocument.setAttr(inId, inWatch.key, next, false);
                if (inWatch.key == outDocument.classKey)
                {
                    outFrame.mark(inId, DirtyBit::Style);
                }
                else if (inWatch.key == outDocument.idKey || inWatch.key == outDocument.styleKey)
                {
                    outFrame.mark(inId, DirtyBit::Style);
                }
                else if (inWatch.key == outDocument.isOpenKey)
                {
                    seedWindowLocals(outDocument, inId);
                    refreshVisible(outDocument, outFrame, inId);
                }

                const String attrName = outDocument.keyName(inWatch.key);
                if (attrName.equals("source", "name", "title"))
                {
                    seedWindowLocals(outDocument, inId);
                    graftIcon(outDocument, outFrame, inId);
                    outFrame.mark(inId, DirtyBit::Style | DirtyBit::Layout | DirtyBit::Paint);
                }
                return;
            }

            case WatchSlot::If:
                refreshVisible(outDocument, outFrame, inId);
                return;

            case WatchSlot::For:
                syncRepeat(outDocument, outFrame, inId);
                return;
            }
        }

        static void bindWatches(Document& outDocument, Frame& outFrame)
        {
            for (NodeId id : outDocument.watchNodes)
            {
                if (!outFrame.alive(id) || id >= outDocument.watches.size())
                {
                    continue;
                }

                bool bVis = !outDocument.dirIf[id].isEmpty() ||
                            !outDocument.attr(id, outDocument.isOpenKey).isEmpty();
                for (const Watch& watch : outDocument.watches[id])
                {
                    applyWatch(outDocument, outFrame, id, watch);
                }

                if (bVis)
                {
                    refreshVisible(outDocument, outFrame, id);
                }
            }
        }

        static void bindNode(Document& outDocument, Frame& outFrame, NodeId inId)
        {
            seedWindowLocals(outDocument, inId);
            graftIcon(outDocument, outFrame, inId);
            refreshVisible(outDocument, outFrame, inId);
            if (outDocument.kind[inId] == Kind::Pool && outFrame.visible[inId] != 0)
            {
                syncRepeat(outDocument, outFrame, inId);
            }
        }

        static void walkBind(Document& outDocument, Frame& outFrame, NodeId inId)
        {
            if (!outFrame.alive(inId))
            {
                return;
            }

            const Dirty flags = outFrame.dirty[inId];
            if ((flags & (DirtyBit::Bind | DirtyBit::BindDesc)) == 0)
            {
                return;
            }

            if (flags & DirtyBit::Bind)
            {
                bindNode(outDocument, outFrame, inId);
            }

            NodeId child = outFrame.firstChild[inId];
            while (child != InvalidNode)
            {
                const NodeId next = outFrame.nextSibling[child];
                walkBind(outDocument, outFrame, child);
                child = next;
            }

            outFrame.clear(inId, DirtyBit::Bind | DirtyBit::BindDesc);
        }

        void bind(Document& outDocument, Frame& outFrame, NodeId inRoot)
        {
            if (inRoot == InvalidNode)
            {
                return;
            }

            bindWatches(outDocument, outFrame);
            walkBind(outDocument, outFrame, inRoot);
            if (!outDocument.repeats.empty())
            {
                bindWatches(outDocument, outFrame);
            }
        }
    }
}
