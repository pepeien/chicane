#include "Chicane/Grid/Style/Computed.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

#include "Chicane/Core/Color.hpp"
#include "Chicane/Grid/Size.hpp"
#include "Chicane/Grid/Size/Direction.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Grid/Document.hpp"
#include "Chicane/Grid/Frame.hpp"

namespace Chicane
{
    namespace Grid
    {
        static String stripComments(const String& inSource)
        {
            const std::string& source = inSource.toStandard();
            std::string        result;
            result.reserve(source.size());

            for (std::size_t i = 0; i < source.size();)
            {
                if (i + 1 < source.size() && source[i] == '/' && source[i + 1] == '*')
                {
                    i += 2;
                    while (i + 1 < source.size() && !(source[i] == '*' && source[i + 1] == '/'))
                    {
                        ++i;
                    }
                    i = i + 1 < source.size() ? i + 2 : source.size();
                    continue;
                }

                if (i + 1 < source.size() && source[i] == '/' && source[i + 1] == '/')
                {
                    while (i < source.size() && source[i] != '\n')
                    {
                        ++i;
                    }
                    continue;
                }

                result.push_back(source[i]);
                ++i;
            }

            return String(result);
        }

        static void skipSpace(const std::string& inSource, std::size_t& outIndex)
        {
            while (outIndex < inSource.size() && (inSource[outIndex] == ' ' || inSource[outIndex] == '\t' ||
                                                  inSource[outIndex] == '\n' || inSource[outIndex] == '\r'))
            {
                ++outIndex;
            }
        }

        static bool isPseudoClass(const std::string& inPart, std::size_t inIndex)
        {
            if (inIndex >= inPart.size() || inPart[inIndex] != ':')
            {
                return false;
            }

            if (inIndex + 1 < inPart.size() && inPart[inIndex + 1] == ':')
            {
                return false;
            }

            std::size_t end = inIndex + 1;
            while (end < inPart.size() && inPart[end] != '.' && inPart[end] != '#' && inPart[end] != ':')
            {
                ++end;
            }

            const String name(inPart.substr(inIndex + 1, end - (inIndex + 1)));
            return name.equals("hover", "active", "focus", "visited", "disabled", "checked");
        }

        static SimpleSelector parseSimple(const String& inPart)
        {
            SimpleSelector selector;
            const std::string part = inPart.trim().toStandard();
            if (part.empty())
            {
                return selector;
            }

            std::size_t index = 0;
            if (part[0] != '.' && part[0] != '#' && !isPseudoClass(part, 0))
            {
                while (index < part.size() && part[index] != '.' && part[index] != '#' &&
                       !isPseudoClass(part, index))
                {
                    ++index;
                }
                selector.tag = String(part.substr(0, index));
            }

            while (index < part.size())
            {
                const char token = part[index];
                ++index;
                std::size_t end = index;
                while (end < part.size() && part[end] != '.' && part[end] != '#' && part[end] != ':')
                {
                    ++end;
                }
                const String value = String(part.substr(index, end - index));
                if (token == '#')
                {
                    selector.id = value;
                }
                else if (token == '.' && !value.isEmpty())
                {
                    selector.classes.push_back(value);
                }
                else if (token == ':' && value.equals("hover"))
                {
                    selector.bHover = true;
                }
                index = end;
            }

            return selector;
        }

        static Selector parseSelector(const String& inSelector)
        {
            Selector selector;
            const std::vector<String> parts = inSelector.trim().split(" ");
            for (const String& part : parts)
            {
                if (part.trim().isEmpty())
                {
                    continue;
                }

                selector.parts.push_back(parseSimple(part));
            }

            return selector;
        }

        static String substituteVars(
            const String& inValue, const std::unordered_map<String, String>& inVariables
        )
        {
            const std::string& source = inValue.toStandard();
            std::string        result;
            result.reserve(source.size());

            for (std::size_t index = 0; index < source.size();)
            {
                if (source[index] != '$')
                {
                    result.push_back(source[index]);
                    ++index;
                    continue;
                }

                std::size_t end = index + 1;
                while (end < source.size() &&
                       (std::isalnum(static_cast<unsigned char>(source[end])) || source[end] == '_' ||
                        source[end] == '-'))
                {
                    ++end;
                }

                const String key(source.substr(index, end - index));
                const auto   found = inVariables.find(key);
                if (found != inVariables.end())
                {
                    result += found->second.toStandard();
                    index = end;
                    continue;
                }

                result.push_back(source[index]);
                ++index;
            }

            return String(result);
        }

        static void parseProperties(
            const String&                                inBody,
            std::unordered_map<String, String>&          outProperties,
            const std::unordered_map<String, String>&    inVariables,
            std::unordered_map<String, String>*          outVariables = nullptr
        )
        {
            const std::vector<String> statements = inBody.split(";");
            for (const String& statement : statements)
            {
                const String trimmed = statement.trim();
                if (trimmed.isEmpty())
                {
                    continue;
                }

                const std::size_t colon = trimmed.find(":");
                if (colon == String::npos)
                {
                    continue;
                }

                const String rawName = trimmed.substr(0, colon).trim();
                const String name    = rawName.toLower();
                const String value   = substituteVars(trimmed.substr(colon + 1).trim(), inVariables);
                if (name.isEmpty() || name.startsWith("@"))
                {
                    continue;
                }

                if (rawName.startsWith("$"))
                {
                    if (outVariables && !value.isEmpty())
                    {
                        (*outVariables)[rawName] = value;
                    }

                    continue;
                }

                outProperties[name] = value;
            }
        }

        static String stripNested(const String& inValue)
        {
            String        result;
            std::uint32_t depth = 0;
            for (char character : inValue.toStandard())
            {
                if (character == '{')
                {
                    ++depth;
                    continue;
                }

                if (character == '}')
                {
                    if (depth > 0)
                    {
                        --depth;
                    }
                    continue;
                }

                if (depth == 0)
                {
                    result.append(character);
                }
            }

            return result;
        }

        static String resolveSelector(const String& inParent, const String& inSelector)
        {
            const String selector = inSelector.trim();
            if (selector.startsWith("&"))
            {
                return inParent + selector.substr(1);
            }

            if (!inParent.isEmpty())
            {
                return inParent + " " + selector;
            }

            return selector;
        }

        static void parseRulesets(
            const std::string&                     source,
            std::size_t                            inStart,
            std::size_t                            inEnd,
            const String&                          inParent,
            Program&                               outProgram,
            std::uint32_t&                         outOrder,
            std::unordered_map<String, String>     inVariables
        )
        {
            std::size_t index = inStart;
            while (index < inEnd)
            {
                skipSpace(source, index);
                if (index >= inEnd || source[index] == '}')
                {
                    break;
                }

                if (source[index] == '@')
                {
                    const std::size_t at = index;
                    while (index < inEnd && source[index] != ';' && source[index] != '{')
                    {
                        ++index;
                    }
                    const String atHeader = String(source.substr(at, index - at)).trim();
                    if (index < inEnd && source[index] == '{')
                    {
                        int depth = 1;
                        ++index;
                        const std::size_t bodyStart = index;
                        while (index < inEnd && depth > 0)
                        {
                            if (source[index] == '{')
                            {
                                ++depth;
                            }
                            else if (source[index] == '}')
                            {
                                --depth;
                            }
                            ++index;
                        }

                        if (atHeader.startsWith("@keyframes"))
                        {
                            const String name = atHeader.substr(10).trim();
                            if (!name.isEmpty())
                            {
                                Program           inner;
                                std::uint32_t     innerOrder = 0;
                                const std::size_t bodyEnd    = index > bodyStart ? index - 1 : bodyStart;
                                parseRulesets(
                                    source,
                                    bodyStart,
                                    bodyEnd,
                                    String(),
                                    inner,
                                    innerOrder,
                                    inVariables
                                );
                                for (const Rule& rule : inner.rules)
                                {
                                    if (rule.selectors.empty() || rule.selectors[0].parts.empty())
                                    {
                                        continue;
                                    }

                                    const String token = rule.selectors[0].parts[0].tag.trim().toLower();
                                    Keyframe     frame;
                                    frame.properties = rule.properties;
                                    if (token.equals("from"))
                                    {
                                        frame.offset = 0.0f;
                                    }
                                    else if (token.equals("to"))
                                    {
                                        frame.offset = 1.0f;
                                    }
                                    else if (token.endsWith("%"))
                                    {
                                        frame.offset = Xml::parseFloat(token.substr(0, token.size() - 1), 0.0f) /
                                                       100.0f;
                                    }
                                    else
                                    {
                                        continue;
                                    }

                                    outProgram.keyframes[name].push_back(std::move(frame));
                                }

                                auto& frames = outProgram.keyframes[name];
                                std::sort(
                                    frames.begin(),
                                    frames.end(),
                                    [](const Keyframe& inLeft, const Keyframe& inRight)
                                    {
                                        return inLeft.offset < inRight.offset;
                                    }
                                );
                            }
                        }
                    }
                    else if (index < inEnd)
                    {
                        ++index;
                    }
                    continue;
                }

                const std::size_t open = source.find('{', index);
                if (open == std::string::npos || open >= inEnd)
                {
                    break;
                }

                const std::size_t statement = source.find(';', index);
                if (statement != std::string::npos && statement < open)
                {
                    const String decl = String(source.substr(index, statement - index)).trim();
                    const std::size_t colon = decl.find(":");
                    if (colon != String::npos)
                    {
                        const String name  = decl.substr(0, colon).trim();
                        const String value = substituteVars(decl.substr(colon + 1).trim(), inVariables);
                        if (name.startsWith("$") && !value.isEmpty())
                        {
                            inVariables[name] = value;
                        }
                    }

                    index = statement + 1;
                    continue;
                }

                int         depth = 1;
                std::size_t close = open + 1;
                while (close < inEnd && depth > 0)
                {
                    if (source[close] == '{')
                    {
                        ++depth;
                    }
                    else if (source[close] == '}')
                    {
                        --depth;
                    }
                    ++close;
                }

                const String header = String(source.substr(index, open - index));
                const String body   = String(source.substr(open + 1, (close - 1) - (open + 1)));
                const std::vector<String> selectors = header.split(",");
                for (const String& selector : selectors)
                {
                    const String resolved = resolveSelector(inParent, selector);
                    if (resolved.trim().isEmpty())
                    {
                        continue;
                    }

                    Rule rule;
                    rule.order = outOrder++;
                    parseProperties(stripNested(body), rule.properties, inVariables, &rule.variables);
                    Selector parsed = parseSelector(resolved);
                    if (!parsed.parts.empty())
                    {
                        rule.selectors.push_back(std::move(parsed));
                    }

                    if (!rule.selectors.empty())
                    {
                        outProgram.rules.push_back(std::move(rule));
                    }

                    parseRulesets(body.toStandard(), 0, body.size(), resolved, outProgram, outOrder, inVariables);
                }

                index = close;
            }
        }

        Program Program::parse(const String& inSource)
        {
            Program program;
            const std::string source = stripComments(inSource).toStandard();
            std::uint32_t     order  = 0;
            parseRulesets(
                source, 0, source.size(), String(), program, order, std::unordered_map<String, String>()
            );
            program.rebuildIndex();

            return program;
        }

        void Program::append(const Program& inOther)
        {
            rules.insert(rules.end(), inOther.rules.begin(), inOther.rules.end());
            for (const auto& pair : inOther.keyframes)
            {
                std::vector<Keyframe>& frames = keyframes[pair.first];
                frames.insert(frames.end(), pair.second.begin(), pair.second.end());
            }
            rebuildIndex();
        }

        void Program::rebuildIndex()
        {
            byTag.clear();
            byClass.clear();
            byId.clear();
            universal.clear();
            for (std::uint32_t index = 0; index < static_cast<std::uint32_t>(rules.size()); ++index)
            {
                for (const Selector& selector : rules[index].selectors)
                {
                    if (selector.parts.empty())
                    {
                        universal.push_back(index);
                        continue;
                    }

                    const SimpleSelector& last  = selector.parts.back();
                    bool                  bKeyed = false;
                    if (!last.tag.isEmpty() && !last.tag.equals("*"))
                    {
                        byTag[last.tag].push_back(index);
                        bKeyed = true;
                    }
                    if (!last.id.isEmpty())
                    {
                        byId[last.id].push_back(index);
                        bKeyed = true;
                    }
                    for (const String& name : last.classes)
                    {
                        byClass[name].push_back(index);
                        bKeyed = true;
                    }

                    if (!bKeyed)
                    {
                        universal.push_back(index);
                    }
                }
            }
        }

        Length parseLength(const String& inValue)
        {
            const String value = inValue.trim();
            if (value.isEmpty())
            {
                return Length();
            }

            const String lower = value.toLower();
            if (lower.equals("auto", "none", "inherit", "unset", "initial"))
            {
                return Length();
            }

            Length length;
            length.source = value;
            return length;
        }

        float resolveLength(
            const Length& inLength,
            float         inParent,
            bool          bParentDefinite,
            float         inFontSize,
            const Vec2&   inViewport
        )
        {
            if (inLength.isAuto())
            {
                return -1.0f;
            }

            if (inLength.bCached && inLength.bCachedDefinite == bParentDefinite &&
                inLength.parent == inParent && inLength.font == inFontSize &&
                inLength.viewport == inViewport)
            {
                return inLength.px;
            }

            if (!bParentDefinite && inLength.source.contains("%"))
            {
                inLength.px              = -1.0f;
                inLength.parent          = inParent;
                inLength.font            = inFontSize;
                inLength.viewport        = inViewport;
                inLength.bCached         = true;
                inLength.bCachedDefinite = bParentDefinite;
                return -1.0f;
            }

            Size size;
            size.setFontSize(inFontSize);
            size.setRootFontSize(Size::ROOT_FONT_SIZE);
            size.setRoot(inViewport);
            size.setParent(Vec2(inParent, inParent));
            const float px = size.parse(inLength.source, SizeDirection::Horizontal);
            inLength.px              = px;
            inLength.parent          = inParent;
            inLength.font            = inFontSize;
            inLength.viewport        = inViewport;
            inLength.bCached         = true;
            inLength.bCachedDefinite = bParentDefinite;
            return px;
        }

        static String unwrapMustache(const String& inValue)
        {
            const String value = inValue.trim();
            if (value.startsWith(REFERENCE_OPENING) && value.endsWith(REFERENCE_CLOSING))
            {
                return value.getBetween(REFERENCE_OPENING, REFERENCE_CLOSING).trim();
            }

            return value;
        }

        static String rawAttrNamed(const Document& inDocument, NodeId inId, const String& inName)
        {
            const AttrKey key = inDocument.findKey(inName);
            if (key == 0 || inId >= inDocument.rawAttrs.size())
            {
                return String();
            }

            for (const Attr& attr : inDocument.rawAttrs[inId])
            {
                if (attr.key == key)
                {
                    return attr.value;
                }
            }

            return String();
        }

        static String resolveRefPath(
            const Document& inDocument, const Frame& inFrame, NodeId inId, const String& inPath
        )
        {
            const String path = inPath.trim();
            if (path.isEmpty())
            {
                return String();
            }

            const std::vector<String> parts = path.split(".");
            if (!parts.empty() && !parts[0].isEmpty())
            {
                for (NodeId node = inId; node != InvalidNode; node = inFrame.parent[node])
                {
                    const String raw = rawAttrNamed(inDocument, node, parts[0]);
                    if (raw.isEmpty())
                    {
                        continue;
                    }

                    String key = unwrapMustache(raw);
                    String rest;
                    for (std::size_t index = 1; index < parts.size(); ++index)
                    {
                        if (index > 1)
                        {
                            rest += ".";
                        }
                        rest += parts[index];
                        key += ".";
                        key += parts[index];
                    }

                    const String value = inDocument.lookup(node, key, inFrame);
                    if (!value.isEmpty())
                    {
                        return value;
                    }

                    if (!rest.isEmpty())
                    {
                        const auto local = inDocument.locals.find(node);
                        if (local != inDocument.locals.end())
                        {
                            const auto found = local->second.find(rest);
                            if (found != local->second.end() && !found->second.isEmpty())
                            {
                                return found->second;
                            }
                        }

                        const String nested = inDocument.lookup(node, rest, inFrame);
                        if (!nested.isEmpty())
                        {
                            return nested;
                        }
                    }
                }
            }

            return inDocument.lookup(inId, path, inFrame);
        }

        static String expandRefs(
            const String& inValue, const Document& inDocument, const Frame& inFrame, NodeId inId
        )
        {
            std::string result = inValue.toStandard();
            while (true)
            {
                const std::size_t at = result.find("ref(");
                if (at == std::string::npos)
                {
                    break;
                }

                std::size_t close = at + 4;
                int         depth = 1;
                if (close >= result.size() || result[close - 1] != '(')
                {
                    break;
                }

                while (close < result.size() && depth > 0)
                {
                    if (result[close] == '(')
                    {
                        ++depth;
                    }
                    else if (result[close] == ')')
                    {
                        --depth;
                    }
                    ++close;
                }

                const std::string path = result.substr(at + 4, (close > at + 5 ? (close - 1) - (at + 4) : 0));
                const String      resolved =
                    resolveRefPath(inDocument, inFrame, inId, String(path).trim());
                result.replace(at, close - at, resolved.toStandard());
            }

            return String(result);
        }

        static float parseBlur(const String& inValue)
        {
            const String value = inValue.trim().toLower();
            if (value.isEmpty() || value.equals("none"))
            {
                return 0.0f;
            }

            float             blur   = 0.0f;
            const std::string source = value.toStandard();
            std::size_t       index  = 0;
            while (index < source.size())
            {
                const std::size_t at = source.find("blur(", index);
                if (at == std::string::npos)
                {
                    break;
                }

                std::size_t close = at + 5;
                int         depth = 1;
                while (close < source.size() && depth > 0)
                {
                    if (source[close] == '(')
                    {
                        ++depth;
                    }
                    else if (source[close] == ')')
                    {
                        --depth;
                    }
                    ++close;
                }

                const String arg(source.substr(at + 5, close > at + 6 ? (close - 1) - (at + 5) : 0));
                Size         size;
                const float  radius = (std::max)(0.0f, size.parse(arg.trim(), SizeDirection::Horizontal));

                blur  = std::sqrt((blur * blur) + (radius * radius));
                index = close;
            }

            return blur;
        }

        static bool hasClass(const String& inList, const String& inClass)
        {
            const std::vector<String> parts = inList.split(" ");
            for (const String& part : parts)
            {
                if (part.trim().equals(inClass))
                {
                    return true;
                }
            }

            return false;
        }

        static bool isHoverTarget(const Frame& inFrame, NodeId inId)
        {
            for (NodeId current = inFrame.hovered; current != InvalidNode; current = inFrame.parent[current])
            {
                if (current == inId)
                {
                    return true;
                }
            }

            return false;
        }

        static bool matchSimple(
            const Document& inDocument, const Frame& inFrame, NodeId inId, const SimpleSelector& inSelector
        )
        {
            if (!inSelector.tag.isEmpty() && !inSelector.tag.equals("*") &&
                !inDocument.tag[inId].equals(inSelector.tag))
            {
                return false;
            }

            if (inSelector.bHover && !isHoverTarget(inFrame, inId))
            {
                return false;
            }

            if (!inSelector.id.isEmpty() && !inDocument.elementId[inId].equals(inSelector.id))
            {
                return false;
            }

            for (const String& name : inSelector.classes)
            {
                if (!hasClass(inDocument.className[inId], name))
                {
                    return false;
                }
            }

            return true;
        }

        static bool matchSelector(const Document& inDocument, const Frame& inFrame, NodeId inId, const Selector& inSelector)
        {
            if (inSelector.parts.empty())
            {
                return false;
            }

            NodeId      current = inId;
            const int   last    = static_cast<int>(inSelector.parts.size()) - 1;
            if (!matchSimple(inDocument, inFrame, current, inSelector.parts[static_cast<std::size_t>(last)]))
            {
                return false;
            }

            current = inFrame.parent[current];
            for (int index = last - 1; index >= 0; --index)
            {
                bool bFound = false;
                if (inId < inDocument.grafted.size() && inDocument.grafted[inId] != 0 &&
                    matchSimple(
                        inDocument, inFrame, inId, inSelector.parts[static_cast<std::size_t>(index)]
                    ))
                {
                    bFound  = true;
                    current = inFrame.parent[inId];
                }

                while (!bFound && current != InvalidNode)
                {
                    if (matchSimple(
                            inDocument, inFrame, current, inSelector.parts[static_cast<std::size_t>(index)]
                        ))
                    {
                        bFound  = true;
                        current = inFrame.parent[current];
                        break;
                    }

                    current = inFrame.parent[current];
                }

                if (!bFound)
                {
                    return false;
                }
            }

            return true;
        }

        static std::vector<Length> parseLengthList(const String& inValue)
        {
            std::vector<Length> values;
            const std::string source = inValue.trim().toStandard();
            std::string         token;
            int                 depth = 0;
            auto flush = [&]()
            {
                if (token.empty())
                {
                    return;
                }

                values.push_back(parseLength(String(token)));
                token.clear();
            };

            for (char character : source)
            {
                if (character == '(')
                {
                    ++depth;
                }
                else if (character == ')')
                {
                    depth = (std::max)(0, depth - 1);
                }

                if ((character == ' ' || character == '\t') && depth == 0)
                {
                    flush();
                    continue;
                }

                token.push_back(character);
            }

            flush();
            return values;
        }

        static void applyEdges(Edges& outEdges, const String& inValue)
        {
            const std::vector<Length> values = parseLengthList(inValue);
            if (values.empty())
            {
                return;
            }

            if (values.size() == 1)
            {
                outEdges.top = outEdges.right = outEdges.bottom = outEdges.left = values[0];
                return;
            }

            if (values.size() == 2)
            {
                outEdges.top    = values[0];
                outEdges.bottom = values[0];
                outEdges.right  = values[1];
                outEdges.left   = values[1];
                return;
            }

            if (values.size() == 3)
            {
                outEdges.top    = values[0];
                outEdges.right  = values[1];
                outEdges.left   = values[1];
                outEdges.bottom = values[2];
                return;
            }

            outEdges.top    = values[0];
            outEdges.right  = values[1];
            outEdges.bottom = values[2];
            outEdges.left   = values[3];
        }

        static void applyProperty(
            Computed&     outStyle,
            const String& inName,
            const String& inValue,
            float         inParentFont,
            const Vec2&   inViewport
        )
        {
            const String value = inValue.trim().toLower();
            if (inName.equals("display"))
            {
                if (value.equals("flex"))
                {
                    outStyle.display = Display::Flex;
                }
                else if (value.equals("none"))
                {
                    outStyle.display = Display::None;
                }
                else if (value.equals("contents"))
                {
                    outStyle.display = Display::Contents;
                }
                else
                {
                    outStyle.display = Display::Block;
                }
                return;
            }

            if (inName.equals("flex-direction"))
            {
                outStyle.flexDirection = value.equals("row") ? FlexDirection::Row : FlexDirection::Column;
                return;
            }

            if (inName.equals("position"))
            {
                outStyle.position = value.equals("absolute") ? Position::Absolute : Position::Relative;
                return;
            }

            if (inName.equals("top"))
            {
                outStyle.top = parseLength(inValue);
                return;
            }

            if (inName.equals("right"))
            {
                outStyle.right = parseLength(inValue);
                return;
            }

            if (inName.equals("bottom"))
            {
                outStyle.bottom = parseLength(inValue);
                return;
            }

            if (inName.equals("left"))
            {
                outStyle.left = parseLength(inValue);
                return;
            }

            if (inName.equals("overflow"))
            {
                outStyle.overflow = value.equals("hidden") ? Overflow::Hidden : Overflow::Visible;
                return;
            }

            if (inName.equals("width"))
            {
                outStyle.width = parseLength(inValue);
                return;
            }

            if (inName.equals("height"))
            {
                outStyle.height = parseLength(inValue);
                return;
            }

            if (inName.equals("gap"))
            {
                const std::vector<Length> values = parseLengthList(inValue);
                if (values.empty())
                {
                    return;
                }

                if (values.size() == 1)
                {
                    outStyle.gapX = values[0];
                    outStyle.gapY = values[0];
                    return;
                }

                outStyle.gapY = values[0];
                outStyle.gapX = values[1];
                return;
            }

            if (inName.equals("flex-grow"))
            {
                outStyle.flexGrow = Xml::parseFloat(value, 0.0f);
                return;
            }

            if (inName.equals("padding"))
            {
                applyEdges(outStyle.padding, inValue);
                return;
            }

            if (inName.equals("padding-top"))
            {
                outStyle.padding.top = parseLength(inValue);
                return;
            }

            if (inName.equals("padding-right"))
            {
                outStyle.padding.right = parseLength(inValue);
                return;
            }

            if (inName.equals("padding-bottom"))
            {
                outStyle.padding.bottom = parseLength(inValue);
                return;
            }

            if (inName.equals("padding-left"))
            {
                outStyle.padding.left = parseLength(inValue);
                return;
            }

            if (inName.equals("margin"))
            {
                applyEdges(outStyle.margin, inValue);
                return;
            }

            if (inName.equals("margin-top"))
            {
                outStyle.margin.top = parseLength(inValue);
                return;
            }

            if (inName.equals("margin-right"))
            {
                outStyle.margin.right = parseLength(inValue);
                return;
            }

            if (inName.equals("margin-bottom"))
            {
                outStyle.margin.bottom = parseLength(inValue);
                return;
            }

            if (inName.equals("margin-left"))
            {
                outStyle.margin.left = parseLength(inValue);
                return;
            }

            if (inName.equals("color"))
            {
                outStyle.color = Color::toRgba(inValue);
                return;
            }

            if (inName.equals("background", "background-color"))
            {
                outStyle.background = Color::toRgba(inValue);
                return;
            }

            auto applyBorder = [&](bool bTop, bool bRight, bool bBottom, bool bLeft)
            {
                float       width = 0.0f;
                Color::Rgba color(0, 0, 0, 255);
                bool        bNone = false;
                for (const String& token : inValue.trim().split(" "))
                {
                    const String part = token.trim();
                    if (part.isEmpty())
                    {
                        continue;
                    }

                    const String lower = part.toLower();
                    if (lower.equals("none", "hidden"))
                    {
                        bNone = true;
                        continue;
                    }

                    if (lower.equals("solid", "dashed", "dotted", "double"))
                    {
                        continue;
                    }

                    if (part.startsWith("#") || lower.startsWith("rgb"))
                    {
                        color = Color::toRgba(part);
                        continue;
                    }

                    Size size;
                    size.setFontSize(inParentFont);
                    size.setRootFontSize(Size::ROOT_FONT_SIZE);
                    size.setRoot(inViewport);
                    size.setParent(inViewport);
                    const float parsed = size.parse(part, SizeDirection::Horizontal);
                    if (parsed >= 0.0f)
                    {
                        width = parsed;
                    }
                }

                if (bNone)
                {
                    width = 0.0f;
                }

                if (bTop)
                {
                    outStyle.borderTop      = width;
                    outStyle.borderColorTop = color;
                }
                if (bRight)
                {
                    outStyle.borderRight      = width;
                    outStyle.borderColorRight = color;
                }
                if (bBottom)
                {
                    outStyle.borderBottom      = width;
                    outStyle.borderColorBottom = color;
                }
                if (bLeft)
                {
                    outStyle.borderLeft      = width;
                    outStyle.borderColorLeft = color;
                }
            };

            if (inName.equals("border"))
            {
                applyBorder(true, true, true, true);
                return;
            }

            if (inName.equals("border-top"))
            {
                applyBorder(true, false, false, false);
                return;
            }

            if (inName.equals("border-right"))
            {
                applyBorder(false, true, false, false);
                return;
            }

            if (inName.equals("border-bottom"))
            {
                applyBorder(false, false, true, false);
                return;
            }

            if (inName.equals("border-left"))
            {
                applyBorder(false, false, false, true);
                return;
            }

            if (inName.equals("font-size"))
            {
                Size size;
                size.setFontSize(inParentFont);
                size.setRootFontSize(Size::ROOT_FONT_SIZE);
                size.setRoot(inViewport);
                size.setParent(Vec2(inParentFont, inParentFont));
                const float parsed = size.parse(inValue, SizeDirection::Vertical);
                if (parsed > 0.0f)
                {
                    outStyle.fontSize = parsed;
                }
                return;
            }

            if (inName.equals("font-family"))
            {
                outStyle.fontFamily = inValue.trim();
                return;
            }

            if (inName.equals("z-index"))
            {
                outStyle.zIndex = Xml::parseInt(value, 0);
                return;
            }

            if (inName.equals("backdrop-filter"))
            {
                outStyle.backdropBlur = parseBlur(inValue);
                return;
            }

            if (inName.equals("escape"))
            {
                outStyle.bEscape = Xml::parseBool(value, false);
                return;
            }

            if (inName.equals("cursor"))
            {
                if (value.equals("pointer"))
                {
                    outStyle.cursor = WindowCursor::Pointer;
                }
                else if (value.equals("text"))
                {
                    outStyle.cursor = WindowCursor::Text;
                }
                else if (value.equals("none"))
                {
                    outStyle.cursor = WindowCursor::None;
                }
                else
                {
                    outStyle.cursor = WindowCursor::Default;
                }
                return;
            }

            if (inName.equals("opacity"))
            {
                outStyle.opacity = std::max(0.0f, std::min(1.0f, Xml::parseFloat(value, 1.0f)));
                return;
            }

            if (inName.equals("animation"))
            {
                bool bDuration = false;
                for (const String& token : inValue.split(" "))
                {
                    const String part = token.trim().toLower();
                    if (part.isEmpty())
                    {
                        continue;
                    }

                    if (part.endsWith("ms") || (part.endsWith("s") && !part.endsWith("ms")))
                    {
                        const float ms = part.endsWith("ms")
                                             ? Xml::parseFloat(part.substr(0, part.size() - 2), 0.0f)
                                             : Xml::parseFloat(part.substr(0, part.size() - 1), 0.0f) * 1000.0f;
                        if (!bDuration)
                        {
                            outStyle.animationDuration = ms;
                            bDuration                  = true;
                        }
                        else
                        {
                            outStyle.animationDelay = ms;
                        }
                        continue;
                    }

                    if (part.equals("ease", "linear", "ease-in", "ease-out", "ease-in-out") ||
                        part.startsWith("cubic-bezier"))
                    {
                        continue;
                    }

                    if (part.equals("infinite"))
                    {
                        outStyle.animationIterations = -1;
                        continue;
                    }

                    if (part.equals("forwards", "both"))
                    {
                        outStyle.bAnimationForwards = true;
                        continue;
                    }

                    if (part.equals("none"))
                    {
                        outStyle.animationName = String();
                        continue;
                    }

                    if (part.equals("normal", "reverse", "alternate", "alternate-reverse", "paused",
                                    "running", "backwards"))
                    {
                        continue;
                    }

                    outStyle.animationName = token.trim();
                }
                return;
            }

            if (inName.equals("animation-name"))
            {
                outStyle.animationName = value.equals("none") ? String() : inValue.trim();
                return;
            }

            if (inName.equals("animation-duration"))
            {
                outStyle.animationDuration = value.endsWith("ms")
                                                 ? Xml::parseFloat(value.substr(0, value.size() - 2), 0.0f)
                                                 : Xml::parseFloat(value.substr(0, value.size() - 1), 0.0f) *
                                                       1000.0f;
                return;
            }

            if (inName.equals("transition"))
            {
                bool bDuration = false;
                for (const String& token : inValue.split(" "))
                {
                    const String part = token.trim().toLower();
                    if (part.isEmpty())
                    {
                        continue;
                    }

                    if (part.endsWith("ms") || (part.endsWith("s") && !part.endsWith("ms")))
                    {
                        const float ms = part.endsWith("ms")
                                             ? Xml::parseFloat(part.substr(0, part.size() - 2), 0.0f)
                                             : Xml::parseFloat(part.substr(0, part.size() - 1), 0.0f) * 1000.0f;
                        if (!bDuration)
                        {
                            outStyle.transitionDuration = ms;
                            bDuration                   = true;
                        }
                        continue;
                    }

                    if (part.equals("ease", "linear", "ease-in", "ease-out", "ease-in-out") ||
                        part.startsWith("cubic-bezier"))
                    {
                        continue;
                    }

                    outStyle.transitionProperty = part;
                }
                return;
            }
        }

        static Computed compute(
            Document&     inDocument,
            Frame&        inFrame,
            NodeId        inId,
            const Program& inProgram
        )
        {
            Computed computed;
            float    parentFont = computed.fontSize;
            const NodeId owner = inFrame.parent[inId];
            if (owner != InvalidNode)
            {
                computed.color      = inFrame.style[owner].color;
                computed.fontSize   = inFrame.style[owner].fontSize;
                computed.fontFamily = inFrame.style[owner].fontFamily;
                parentFont          = inFrame.style[owner].fontSize;
            }

            if (inDocument.kind[inId] == Kind::Pool)
            {
                computed.display = Display::Contents;
            }

            std::vector<NodeId> chain;
            for (NodeId current = inId; current != InvalidNode; current = inFrame.parent[current])
            {
                chain.push_back(current);
            }
            std::reverse(chain.begin(), chain.end());

            auto collectCandidates = [&](NodeId inNode, std::vector<std::uint32_t>& outIds)
            {
                outIds = inProgram.universal;
                const auto tagFound = inProgram.byTag.find(inDocument.tag[inNode]);
                if (tagFound != inProgram.byTag.end())
                {
                    outIds.insert(outIds.end(), tagFound->second.begin(), tagFound->second.end());
                }

                if (!inDocument.elementId[inNode].isEmpty())
                {
                    const auto idFound = inProgram.byId.find(inDocument.elementId[inNode]);
                    if (idFound != inProgram.byId.end())
                    {
                        outIds.insert(outIds.end(), idFound->second.begin(), idFound->second.end());
                    }
                }

                const std::vector<String> classes = inDocument.className[inNode].split(" ");
                for (const String& name : classes)
                {
                    const String trimmed = name.trim();
                    if (trimmed.isEmpty())
                    {
                        continue;
                    }

                    const auto classFound = inProgram.byClass.find(trimmed);
                    if (classFound != inProgram.byClass.end())
                    {
                        outIds.insert(outIds.end(), classFound->second.begin(), classFound->second.end());
                    }
                }

                std::sort(outIds.begin(), outIds.end());
                outIds.erase(std::unique(outIds.begin(), outIds.end()), outIds.end());
            };

            auto ruleMatches = [&](const Rule& inRule, NodeId inNode) -> bool
            {
                for (const Selector& selector : inRule.selectors)
                {
                    if (matchSelector(inDocument, inFrame, inNode, selector))
                    {
                        return true;
                    }
                }

                return false;
            };

            std::unordered_map<String, String> variables;
            std::vector<std::uint32_t>         candidates;
            for (NodeId node : chain)
            {
                collectCandidates(node, candidates);
                for (std::uint32_t ruleId : candidates)
                {
                    const Rule& rule = inProgram.rules[ruleId];
                    if (!ruleMatches(rule, node))
                    {
                        continue;
                    }

                    for (const auto& variable : rule.variables)
                    {
                        variables[variable.first] = substituteVars(variable.second, variables);
                    }
                }
            }

            std::unordered_map<String, String> properties;
            collectCandidates(inId, candidates);
            for (std::uint32_t ruleId : candidates)
            {
                const Rule& rule = inProgram.rules[ruleId];
                if (!ruleMatches(rule, inId))
                {
                    continue;
                }

                for (const auto& property : rule.properties)
                {
                    properties[property.first] = substituteVars(property.second, variables);
                }
            }

            const String inlineStyle = inDocument.attr(inId, inDocument.styleKey);
            if (!inlineStyle.isEmpty())
            {
                parseProperties(inlineStyle, properties, variables);
            }

            for (const auto& property : properties)
            {
                const String resolved =
                    expandRefs(substituteVars(property.second, variables), inDocument, inFrame, inId);
                applyProperty(computed, property.first, resolved, parentFont, inFrame.viewport);
            }

            if (owner != InvalidNode && computed.zIndex == 0)
            {
                computed.zIndex = inFrame.style[owner].zIndex;
            }

            return computed;
        }

        static void walkStyle(Document& outDocument, Frame& outFrame, NodeId inId, const Program& inProgram)
        {
            if (!outFrame.alive(inId))
            {
                return;
            }

            const Dirty flags = outFrame.dirty[inId];
            if ((flags & (DirtyBit::Style | DirtyBit::StyleDesc)) == 0)
            {
                return;
            }

            if (flags & DirtyBit::Style)
            {
                const Computed previous = outFrame.style[inId];
                const Computed next     = compute(outDocument, outFrame, inId, inProgram);
                if (!(next == previous))
                {
                    Motion& motion = outFrame.motion[inId];
                    const String   trans  = next.transitionProperty.toLower();
                    const bool     bTrans = next.transitionDuration > 0.0f;
                    const auto     covers = [&](const char* inName)
                    {
                        return bTrans && (trans.isEmpty() || trans.equals("all") || trans.contains(inName));
                    };
                    if (covers("opacity") && next.opacity != previous.opacity)
                    {
                        motion.fromOpacity   = previous.opacity;
                        motion.toOpacity     = next.opacity;
                        motion.bTransOpacity = true;
                        motion.transElapsed  = 0.0f;
                    }
                    if (covers("background") && !(next.background == previous.background))
                    {
                        motion.fromBg     = previous.background;
                        motion.toBg       = next.background;
                        motion.bTransBg   = true;
                        motion.transElapsed = 0.0f;
                    }
                    if (covers("color") && !(next.color == previous.color) && !trans.contains("background"))
                    {
                        motion.fromColor    = previous.color;
                        motion.toColor      = next.color;
                        motion.bTransColor  = true;
                        motion.transElapsed = 0.0f;
                    }
                    if (!(next.animationName == previous.animationName))
                    {
                        motion.clip    = next.animationName;
                        motion.elapsed = 0.0f;
                    }

                    outFrame.style[inId] = next;
                    outFrame.mark(inId, DirtyBit::Layout | DirtyBit::Paint);
                    const bool bInherit = next.color != previous.color ||
                                          next.fontSize != previous.fontSize ||
                                          !(next.fontFamily == previous.fontFamily) ||
                                          next.display != previous.display ||
                                          next.zIndex != previous.zIndex;
                    if (bInherit)
                    {
                        outFrame.eachChild(
                            inId,
                            [&](NodeId child)
                            {
                                outFrame.mark(child, DirtyBit::Style);
                            }
                        );
                    }
                }
            }

            outFrame.eachChild(
                inId,
                [&](NodeId child)
                {
                    walkStyle(outDocument, outFrame, child, inProgram);
                }
            );

            outFrame.clear(inId, DirtyBit::Style | DirtyBit::StyleDesc);
        }

        void restyle(Document& outDocument, Frame& outFrame, const Program& inProgram, NodeId inRoot)
        {
            if (inRoot == InvalidNode)
            {
                return;
            }

            walkStyle(outDocument, outFrame, inRoot, inProgram);
        }

        static float easeInOut(float inValue)
        {
            const float t = std::max(0.0f, std::min(1.0f, inValue));
            return t * t * (3.0f - 2.0f * t);
        }

        static std::uint8_t mixChannel(std::uint8_t inFrom, std::uint8_t inTo, float inT)
        {
            return static_cast<std::uint8_t>(
                std::max(0.0f, std::min(255.0f, static_cast<float>(inFrom) + (static_cast<float>(inTo) - inFrom) * inT))
            );
        }

        static Color::Rgba mixColor(const Color::Rgba& inFrom, const Color::Rgba& inTo, float inT)
        {
            return Color::Rgba(
                mixChannel(inFrom.r, inTo.r, inT),
                mixChannel(inFrom.g, inTo.g, inT),
                mixChannel(inFrom.b, inTo.b, inT),
                mixChannel(inFrom.a, inTo.a, inT)
            );
        }

        static String keyframeValue(const std::vector<Keyframe>& inFrames, float inT, const String& inName)
        {
            const Keyframe* previous = nullptr;
            const Keyframe* next     = nullptr;
            for (const Keyframe& frame : inFrames)
            {
                const auto found = frame.properties.find(inName);
                if (found == frame.properties.end())
                {
                    continue;
                }

                if (frame.offset <= inT)
                {
                    previous = &frame;
                }
                if (frame.offset >= inT && !next)
                {
                    next = &frame;
                }
            }

            if (!previous && !next)
            {
                return String();
            }

            if (!previous)
            {
                return next->properties.at(inName);
            }

            if (!next || next == previous)
            {
                return previous->properties.at(inName);
            }

            const float span = next->offset - previous->offset;
            const float local = span <= 0.0f ? 1.0f : (inT - previous->offset) / span;
            if (inName.equals("opacity"))
            {
                const float from = Xml::parseFloat(previous->properties.at(inName), 0.0f);
                const float to   = Xml::parseFloat(next->properties.at(inName), 1.0f);
                return String(from + (to - from) * easeInOut(local));
            }

            if (inName.equals("color", "background", "background-color"))
            {
                return next->properties.at(inName);
            }

            return (local < 0.5f ? previous : next)->properties.at(inName);
        }

        bool animate(Frame& outFrame, const Program& inProgram, NodeId inRoot, float inDelta)
        {
            if (inRoot == InvalidNode || inDelta < 0.0f)
            {
                return false;
            }

            const float ms = inDelta;
            bool        bBusy = false;
            for (NodeId id = 1; id < outFrame.size(); ++id)
            {
                if (!outFrame.alive(id) || id >= outFrame.style.size() || id >= outFrame.motion.size())
                {
                    continue;
                }

                Computed&      style  = outFrame.style[id];
                Motion& motion = outFrame.motion[id];
                bool           bPaint = false;

                if (!style.animationName.isEmpty() && style.animationDuration > 0.0f)
                {
                    const auto found = inProgram.keyframes.find(style.animationName);
                    motion.elapsed += ms;
                    float t = 0.0f;
                    if (motion.elapsed > style.animationDelay)
                    {
                        const float play = motion.elapsed - style.animationDelay;
                        if (style.animationIterations < 0)
                        {
                            t     = std::fmod(play, style.animationDuration) / style.animationDuration;
                            bBusy = true;
                        }
                        else
                        {
                            const float total = style.animationDuration *
                                                static_cast<float>(std::max(1, style.animationIterations));
                            if (play >= total)
                            {
                                t = style.bAnimationForwards ? 1.0f : 1.0f;
                            }
                            else
                            {
                                t     = std::fmod(play, style.animationDuration) / style.animationDuration;
                                bBusy = true;
                            }
                        }
                    }
                    else
                    {
                        bBusy = true;
                    }

                    if (found != inProgram.keyframes.end())
                    {
                        const String opacity = keyframeValue(found->second, t, "opacity");
                        if (!opacity.isEmpty())
                        {
                            const float next =
                                std::max(0.0f, std::min(1.0f, Xml::parseFloat(opacity, style.opacity)));
                            if (next != style.opacity)
                            {
                                style.opacity = next;
                                bPaint        = true;
                            }
                        }

                        const String background = keyframeValue(found->second, t, "background-color");
                        if (!background.isEmpty())
                        {
                            const Color::Rgba next = Color::toRgba(background);
                            if (!(next == style.background))
                            {
                                style.background = next;
                                bPaint           = true;
                            }
                        }
                    }
                }

                if (style.transitionDuration > 0.0f &&
                    (motion.bTransOpacity || motion.bTransBg || motion.bTransColor))
                {
                    motion.transElapsed += ms;
                    const float t = easeInOut(
                        std::max(0.0f, std::min(1.0f, motion.transElapsed / style.transitionDuration))
                    );
                    if (motion.bTransOpacity)
                    {
                        style.opacity = motion.fromOpacity + (motion.toOpacity - motion.fromOpacity) * t;
                        bPaint        = true;
                    }
                    if (motion.bTransBg)
                    {
                        style.background = mixColor(motion.fromBg, motion.toBg, t);
                        bPaint           = true;
                    }
                    if (motion.bTransColor)
                    {
                        style.color = mixColor(motion.fromColor, motion.toColor, t);
                        bPaint      = true;
                    }
                    if (t < 1.0f)
                    {
                        bBusy = true;
                    }
                    else
                    {
                        motion.bTransOpacity = false;
                        motion.bTransBg      = false;
                        motion.bTransColor   = false;
                    }
                }

                if (bPaint)
                {
                    outFrame.mark(id, DirtyBit::Paint | DirtyBit::PaintDesc);
                }
            }

            return bBusy;
        }
    }
}
