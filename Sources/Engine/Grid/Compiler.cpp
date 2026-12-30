#include "Chicane/Grid/Compiler.hpp"

#include <cctype>
#include <exception>
#include <unordered_set>

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Xml.hpp"
#include "Chicane/Grid/Component.hpp"

namespace Chicane
{
    namespace Grid
    {
        static bool hasRef(const String& inValue)
        {
            return inValue.contains(REFERENCE_VALUE_OPENING);
        }

        static bool isEventAttr(const String& inName)
        {
            if (inName.size() < 3 || !inName.startsWith("on"))
            {
                return false;
            }

            const std::string& name = inName.toStandard();

            return std::isupper(static_cast<unsigned char>(name[2])) != 0;
        }

        static void parseFor(const String& inValue, String& outVariable, String& outCollection)
        {
            const String value = inValue.trim();

            if (value.isEmpty())
            {
                return;
            }

            const std::size_t colon = value.find(":");

            if (colon != String::npos)
            {
                outVariable   = value.substr(0, colon).trim();
                outCollection = value.substr(colon + 1).trim();

                return;
            }

            const std::size_t token = value.find(" in ");

            if (token != String::npos)
            {
                outVariable   = value.substr(0, token).trim();
                outCollection = value.substr(token + 4).trim();
            }
        }

        static void mergeClass(std::unordered_map<String, String>& ioAttrs, const String& inClass)
        {
            if (inClass.isEmpty())
            {
                return;
            }

            const auto found = ioAttrs.find(CLASS_ATTRIBUTE);

            if (found == ioAttrs.end() || found->second.isEmpty())
            {
                ioAttrs[CLASS_ATTRIBUTE] = inClass;

                return;
            }

            found->second = inClass + " " + found->second;
        }

        static void mergeAttrs(
            std::unordered_map<String, String>& ioUsage, const std::unordered_map<String, String>& inInclude
        )
        {
            for (const auto& pair : inInclude)
            {
                if (pair.first.equals(CLASS_ATTRIBUTE))
                {
                    mergeClass(ioUsage, pair.second);

                    continue;
                }

                if (ioUsage.find(pair.first) == ioUsage.end())
                {
                    ioUsage[pair.first] = pair.second;
                }
            }
        }

        static const Template& compiledInclude(Include& ioInclude)
        {
            if (ioInclude.bCompiled)
            {
                return ioInclude.compiled;
            }

            XmlDocument xml;

            if (!ioInclude.gridXml.isEmpty())
            {
                xml.loadBuffer(ioInclude.gridXml.toChar(), ioInclude.gridXml.size());
            }

            if (ioInclude.gridXml.isEmpty() && !ioInclude.grid.isEmpty())
            {
                try
                {
                    xml = Xml::load(ioInclude.grid);
                }
                catch (const std::exception&)
                {}
            }

            ioInclude.compiled  = compileTemplate(xml.getFirstChild());
            ioInclude.bCompiled = true;

            return ioInclude.compiled;
        }

        static void primeInclude(const String& inTag)
        {
            if (inTag.isEmpty() || Document::findInclude(inTag))
            {
                return;
            }

            static std::unordered_set<String> primed;

            if (!primed.insert(inTag).second)
            {
                return;
            }

            XmlDocument  xml;
            const String markup = String("<") + inTag + "/>";

            if (!xml.loadBuffer(markup.toChar(), markup.size()))
            {
                primed.erase(inTag);

                return;
            }

            Component* created = nullptr;
            try
            {
                created = Component::sCreate(xml.getFirstChild());
            }
            catch (const std::exception&)
            {
                created = nullptr;

                primed.erase(inTag);
            }

            delete created;

            if (!Document::findInclude(inTag))
            {
                primed.erase(inTag);
            }
        }

        static void pushDecal(Document& outDocument, const FileSystem::Path& inDecal)
        {
            if (inDecal.isEmpty() || !FileSystem::exists(inDecal))
            {
                return;
            }

            outDocument.extraDecals.push_back(inDecal);
        }

        static bool projectContent(std::vector<Template>& ioChildren, const std::vector<Template>& inUsage)
        {
            bool bFound = false;

            for (Template& child : ioChildren)
            {
                if (child.tag.equals("Content"))
                {
                    bFound = true;

                    continue;
                }

                if (projectContent(child.children, inUsage))
                {
                    bFound = true;
                }
            }

            if (!bFound)
            {
                return false;
            }

            std::vector<Template> next;

            next.reserve(ioChildren.size() + inUsage.size());

            for (Template& child : ioChildren)
            {
                if (child.tag.equals("Content"))
                {
                    next.insert(next.end(), inUsage.begin(), inUsage.end());

                    continue;
                }

                next.push_back(std::move(child));
            }

            ioChildren = std::move(next);

            return true;
        }

        static void adoptChildren(std::vector<Template>& ioHost, const std::vector<Template>& inUsage)
        {
            if (inUsage.empty())
            {
                return;
            }

            if (!projectContent(ioHost, inUsage))
            {
                ioHost.insert(ioHost.end(), inUsage.begin(), inUsage.end());
            }
        }

        static void compileWatches(Document& outDocument, NodeId inId)
        {
            if (hasRef(outDocument.rawText[inId]))
            {
                outDocument.addWatch(inId, WatchSlot::Text, 0, outDocument.rawText[inId]);
            }

            if (hasRef(outDocument.dirIf[inId]))
            {
                outDocument.addWatch(inId, WatchSlot::If, 0, outDocument.dirIf[inId]);
            }

            for (const Attr& attr : outDocument.rawAttrs[inId])
            {
                if (!hasRef(attr.value))
                {
                    continue;
                }

                if (isEventAttr(outDocument.keyName(attr.key)))
                {
                    continue;
                }

                if (attr.key == outDocument.classKey)
                {
                    outDocument.addWatch(inId, WatchSlot::Class, attr.key, attr.value);

                    continue;
                }

                outDocument.addWatch(inId, WatchSlot::Attr, attr.key, attr.value);
            }

            if (outDocument.kind[inId] == Kind::Pool)
            {
                const auto found = outDocument.repeats.find(inId);

                if (found != outDocument.repeats.end() && !found->second.collection.isEmpty())
                {
                    outDocument.addWatch(inId, WatchSlot::For, 0, found->second.collection);
                }
            }
        }

        static String sideSize(const Document& inDocument, NodeId inId)
        {
            const String size = inDocument.attr(inId, "size").trim();

            return size.isEmpty() ? String("20%") : size;
        }

        static void lowerDock(Document& outDocument, Frame& outFrame, NodeId inParent)
        {
            struct Band
            {
                NodeId id = InvalidNode;
                String side;
                String size;
            };

            std::vector<Band> docks;
            String            left;
            String            right;
            String            top;
            String            bottom;

            outFrame.eachChild(
                inParent,
                [&](NodeId child)
                {
                    if (child >= outDocument.tag.size() || !outDocument.tag[child].equals("DockPanel"))
                    {
                        return;
                    }

                    Band band;
                    band.id   = child;
                    band.side = outDocument.attr(child, "side").trim().toLower();
                    band.size = sideSize(outDocument, child);

                    if (band.side.equals(Style::POSITION_LEFT_ATTRIBUTE_NAME))
                    {
                        left = band.size;
                    }

                    if (band.side.equals(Style::POSITION_RIGHT_ATTRIBUTE_NAME))
                    {
                        right = band.size;
                    }

                    if (band.side.equals(Style::POSITION_TOP_ATTRIBUTE_NAME))
                    {
                        top = band.size;
                    }

                    if (band.side.equals(Style::POSITION_BOTTOM_ATTRIBUTE_NAME))
                    {
                        bottom = band.size;
                    }

                    docks.push_back(std::move(band));
                }
            );

            if (docks.empty())
            {
                return;
            }

            const String topInset    = top.isEmpty() ? String("0") : top;
            const String bottomInset = bottom.isEmpty() ? String("0") : bottom;
            const String leftInset   = left.isEmpty() ? String("0") : left;
            const String rightInset  = right.isEmpty() ? String("0") : right;

            auto write = [&](NodeId inId, const String& inCss)
            {
                String style = outDocument.attr(inId, outDocument.styleKey);

                if (!style.isEmpty() && !style.endsWith(Style::COMMAND_ENDING))
                {
                    style.append(String(Style::COMMAND_ENDING));
                }

                style.append(inCss);
                outDocument.setAttr(inId, outDocument.styleKey, style, true);
            };

            for (const Band& dock : docks)
            {
                if (dock.side.equals(Style::POSITION_LEFT_ATTRIBUTE_NAME))
                {
                    write(
                        dock.id,
                        "position:absolute;left:0;width:" + dock.size + ";top:" + topInset + ";bottom:" + bottomInset
                    );
                }

                if (dock.side.equals(Style::POSITION_RIGHT_ATTRIBUTE_NAME))
                {
                    write(
                        dock.id,
                        "position:absolute;right:0;width:" + dock.size + ";top:" + topInset + ";bottom:" + bottomInset
                    );
                }

                if (dock.side.equals(Style::POSITION_TOP_ATTRIBUTE_NAME))
                {
                    write(
                        dock.id,
                        "position:absolute;top:0;height:" + dock.size + ";left:" + leftInset + ";right:" + rightInset
                    );
                }

                if (dock.side.equals(Style::POSITION_BOTTOM_ATTRIBUTE_NAME))
                {
                    write(
                        dock.id,
                        "position:absolute;bottom:0;height:" + dock.size + ";left:" + leftInset + ";right:" + rightInset
                    );
                }

                if (!dock.side.equals(
                        Style::POSITION_LEFT_ATTRIBUTE_NAME,
                        Style::POSITION_RIGHT_ATTRIBUTE_NAME,
                        Style::POSITION_TOP_ATTRIBUTE_NAME,
                        Style::POSITION_BOTTOM_ATTRIBUTE_NAME
                    ))
                {
                    write(
                        dock.id,
                        "position:absolute;left:" + leftInset + ";right:" + rightInset + ";top:" + topInset +
                            ";bottom:" + bottomInset
                    );
                }
            }
        }

        Template compileTemplate(const XmlNode& inNode)
        {
            Template result;

            if (!inNode || !inNode.isElement())
            {
                return result;
            }

            result.tag        = inNode.getName();
            result.attributes = inNode.getAttributes();

            const auto ifFound = result.attributes.find(IF_DIRECTIVE);

            if (ifFound != result.attributes.end())
            {
                result.dirIf = ifFound->second;

                result.attributes.erase(ifFound);
            }

            const auto forFound = result.attributes.find(FOR_DIRECTIVE);

            if (forFound != result.attributes.end())
            {
                parseFor(forFound->second, result.dirForVariable, result.dirForCollection);
                result.attributes.erase(forFound);
            }

            bool                       bHasElement = false;
            const std::vector<XmlNode> children    = inNode.getChildren();

            for (const XmlNode& child : children)
            {
                if (!child.isElement())
                {
                    continue;
                }

                bHasElement = true;

                result.children.push_back(compileTemplate(child));
            }

            if (!bHasElement)
            {
                result.text = inNode.getText();
            }

            return result;
        }

        NodeId instantiate(
            Document& outDocument, Frame& outFrame, const Template& inTemplate, NodeId inParent, bool bInstance
        )
        {
            if (!inTemplate.dirForCollection.isEmpty() && !bInstance)
            {
                const NodeId pool       = outDocument.create(outFrame, "#repeat");
                outDocument.kind[pool]  = Kind::Pool;
                outDocument.dirIf[pool] = inTemplate.dirIf;

                Repeat repeat;
                repeat.proto                  = inTemplate;
                repeat.proto.dirIf            = String();
                repeat.proto.dirForVariable   = String();
                repeat.proto.dirForCollection = String();
                repeat.variable               = inTemplate.dirForVariable;
                repeat.collection             = inTemplate.dirForCollection;
                outDocument.repeats[pool]     = std::move(repeat);

                if (inParent != InvalidNode)
                {
                    outFrame.append(inParent, pool);
                }

                compileWatches(outDocument, pool);
                outFrame.mark(pool, DirtyBit::All);

                return pool;
            }

            std::unordered_map<String, String> attributes = inTemplate.attributes;
            String                             text       = inTemplate.text;
            String                             dirIf      = inTemplate.dirIf;
            bool                               bGraft     = false;
            std::vector<Template>              grafted;

            primeInclude(inTemplate.tag);

            if (Include* nested = Document::findIncludeMut(inTemplate.tag))
            {
                pushDecal(outDocument, nested->decal);

                const Template& compiled = compiledInclude(*nested);

                if (!compiled.tag.isEmpty())
                {
                    mergeAttrs(attributes, compiled.attributes);

                    if (text.isEmpty())
                    {
                        text = compiled.text;
                    }

                    if (dirIf.isEmpty())
                    {
                        dirIf = compiled.dirIf;
                    }

                    bGraft = true;

                    Template              visual  = compiled;
                    std::vector<Template> payload = inTemplate.children;

                    if (!compiled.tag.equals(inTemplate.tag))
                    {
                        if (Include* inner = Document::findIncludeMut(compiled.tag))
                        {
                            pushDecal(outDocument, inner->decal);

                            visual  = compiledInclude(*inner);
                            payload = compiled.children;

                            payload.insert(payload.end(), inTemplate.children.begin(), inTemplate.children.end());
                        }
                    }

                    if (!visual.tag.equals(inTemplate.tag) && !visual.tag.isEmpty())
                    {
                        Template wrap = visual;

                        adoptChildren(wrap.children, payload);
                        grafted.push_back(std::move(wrap));
                    }
                    else
                    {
                        grafted = visual.children;

                        adoptChildren(grafted, payload);
                    }
                }
            }

            if (grafted.empty() && !inTemplate.children.empty())
            {
                grafted = inTemplate.children;
            }

            const NodeId id = outDocument.create(outFrame, inTemplate.tag);

            outDocument.assignAttrs(id, attributes);

            outDocument.rawText[id]   = text;
            outDocument.boundText[id] = text;
            outDocument.dirIf[id]     = dirIf;
            outDocument.grafted[id]   = bGraft ? 1 : 0;

            if (inTemplate.tag.equals("Text") || !text.isEmpty())
            {
                outDocument.kind[id] = Kind::Text;
            }

            if (inParent != InvalidNode)
            {
                outFrame.append(inParent, id);
            }

            seedWindowLocals(outDocument, id);

            for (const Template& child : grafted)
            {
                instantiate(outDocument, outFrame, child, id, false);
            }

            if (inTemplate.tag.equals("Icon"))
            {
                graftIcon(outDocument, outFrame, id);
            }

            lowerDock(outDocument, outFrame, id);
            compileWatches(outDocument, id);
            outFrame.mark(id, DirtyBit::All);

            return id;
        }

        NodeId compile(Document& outDocument, Frame& outFrame, const XmlNode& inRoot)
        {
            const Template compiled = compileTemplate(inRoot);

            if (compiled.tag.isEmpty())
            {
                return InvalidNode;
            }

            return instantiate(outDocument, outFrame, compiled, InvalidNode, false);
        }

        void seedWindowLocals(Document& outDocument, NodeId inId)
        {
            if (inId == InvalidNode || inId >= outDocument.tag.size())
            {
                return;
            }

            if (outDocument.tag[inId].equals("Tooltip"))
            {
                return;
            }

            const String title  = outDocument.attr(inId, "title").trim();
            const String isOpen = outDocument.attr(inId, outDocument.isOpenKey).trim();

            if (!outDocument.tag[inId].equals("Window") && title.isEmpty() && isOpen.isEmpty())
            {
                return;
            }

            auto& locals        = outDocument.locals[inId];
            locals["title"]     = title;
            locals["bHasTitle"] = title.isEmpty() ? String("false") : String("true");

            if (isOpen.isEmpty())
            {
                if (locals.find("bIsVisible") == locals.end())
                {
                    locals["bIsVisible"] = "true";
                }
            }

            if (!isOpen.isEmpty() && hasRef(isOpen))
            {
                if (locals.find("bIsVisible") == locals.end())
                {
                    locals["bIsVisible"] = "false";
                }
            }

            if (!isOpen.isEmpty() && !hasRef(isOpen))
            {
                const String value = isOpen.toLower();
                locals["bIsVisible"] =
                    value.equals("false", "0", Size::NONE_KEYWORD, "null") ? String("false") : String("true");
            }
        }

        void graftIcon(Document& outDocument, Frame& outFrame, NodeId inId)
        {
            if (inId == InvalidNode || inId >= outDocument.tag.size() || !outDocument.tag[inId].equals("Icon"))
            {
                return;
            }

            const String source = outDocument.attr(inId, "source").trim();
            const String name   = outDocument.attr(inId, "name").trim();

            if (source.isEmpty() || name.isEmpty() || hasRef(source) || hasRef(name))
            {
                return;
            }

            String&      slot = outDocument.locals[inId]["__icon"];
            const String key  = source + "/" + name;

            if (slot.equals(key))
            {
                return;
            }

            NodeId child = outFrame.firstChild[inId];
            while (child != InvalidNode)
            {
                const NodeId next = outFrame.nextSibling[child];

                outDocument.destroyTree(outFrame, child);

                child = next;
            }

            const FileSystem::Path path = FileSystem::Path(source) / (name + Document::EXTENSION);
            XmlDocument            xml;
            try
            {
                xml = Xml::load(path);
            }
            catch (const std::exception&)
            {
                slot = key;

                return;
            }

            const Template compiled = compileTemplate(xml.getFirstChild());

            if (!compiled.tag.isEmpty())
            {
                instantiate(outDocument, outFrame, compiled, inId, false);
            }

            slot = key;

            outFrame.mark(inId, DirtyBit::All);
        }
    }
}
