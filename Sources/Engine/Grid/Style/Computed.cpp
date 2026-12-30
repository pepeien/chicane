#include "Chicane/Grid/Style/Computed.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>

#include "Chicane/Core/Color.hpp"
#include "Chicane/Core/Log.hpp"
#include "Chicane/Grid/Size.hpp"
#include "Chicane/Grid/Size/Direction.hpp"
#include "Chicane/Grid/Style.hpp"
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
            if (inIndex >= inPart.size() || inPart[inIndex] != Style::PSEUDO_CLASS_SELECTOR)
            {
                return false;
            }

            if (inIndex + 1 < inPart.size() && inPart[inIndex + 1] == Style::PSEUDO_CLASS_SELECTOR)
            {
                return false;
            }

            std::size_t end = inIndex + 1;
            while (end < inPart.size() && inPart[end] != Style::CLASS_SELECTOR && inPart[end] != Style::ID_SELECTOR &&
                   inPart[end] != Style::PSEUDO_CLASS_SELECTOR)
            {
                ++end;
            }

            const String name(inPart.substr(inIndex + 1, end - (inIndex + 1)));

            return name.equals(Style::PSEUDO_HOVER_KEYWORD, "active", "focus", "visited", "disabled", "checked");
        }

        static SimpleSelector parseSimple(const String& inPart)
        {
            SimpleSelector    selector;
            const std::string part = inPart.trim().toStandard();

            if (part.empty())
            {
                return selector;
            }

            std::size_t index = 0;

            if (part[0] != Style::CLASS_SELECTOR && part[0] != Style::ID_SELECTOR && !isPseudoClass(part, 0))
            {
                while (index < part.size() && part[index] != Style::CLASS_SELECTOR &&
                       part[index] != Style::ID_SELECTOR && !isPseudoClass(part, index))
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
                while (end < part.size() && part[end] != Style::CLASS_SELECTOR && part[end] != Style::ID_SELECTOR &&
                       part[end] != Style::PSEUDO_CLASS_SELECTOR)
                {
                    ++end;
                }

                const String value = String(part.substr(index, end - index));

                if (token == Style::ID_SELECTOR)
                {
                    selector.id = value;
                }

                if (token == Style::CLASS_SELECTOR && !value.isEmpty())
                {
                    selector.classes.push_back(value);
                }

                if (token == Style::PSEUDO_CLASS_SELECTOR && value.equals(Style::PSEUDO_HOVER_KEYWORD))
                {
                    selector.bIsHovering = true;
                }

                index = end;
            }

            return selector;
        }

        static Selector parseSelector(const String& inSelector)
        {
            Selector                  selector;
            const std::vector<String> parts = inSelector.trim().split(String(Style::SELECTOR_SEPARATOR_SPACE));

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

        static String substituteVars(const String& inValue, const std::unordered_map<String, String>& inVariables)
        {
            const std::string& source = inValue.toStandard();
            std::string        result;

            result.reserve(source.size());

            for (std::size_t index = 0; index < source.size();)
            {
                if (source[index] != Style::VARIABLE_KEYWORD)
                {
                    result.push_back(source[index]);

                    ++index;

                    continue;
                }

                std::size_t end = index + 1;
                while (end < source.size() && (std::isalnum(static_cast<unsigned char>(source[end])) ||
                                               source[end] == '_' || source[end] == '-'))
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
            const String&                             inBody,
            std::unordered_map<String, String>&       outProperties,
            const std::unordered_map<String, String>& inVariables,
            std::unordered_map<String, String>*       outVariables = nullptr
        )
        {
            const std::vector<String> statements = inBody.split(String(Style::COMMAND_ENDING));

            for (const String& statement : statements)
            {
                const String trimmed = statement.trim();

                if (trimmed.isEmpty())
                {
                    continue;
                }

                const std::size_t colon = trimmed.find(String(Style::COMMAND_SPERATOR));

                if (colon == String::npos)
                {
                    continue;
                }

                const String rawName = trimmed.substr(0, colon).trim();
                const String name    = rawName.toLower();
                const String value   = substituteVars(trimmed.substr(colon + 1).trim(), inVariables);

                if (name.isEmpty() || name.startsWith(Style::AT_KEYWORD))
                {
                    continue;
                }

                if (rawName.startsWith(String(Style::VARIABLE_KEYWORD)))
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
                if (character == Style::RULESET_OPENING)
                {
                    ++depth;

                    continue;
                }

                if (character == Style::RULESET_CLOSING)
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

            if (selector.startsWith(String(Style::SELECTOR_INHERITANCE)))
            {
                return inParent + selector.substr(1);
            }

            if (!inParent.isEmpty())
            {
                return inParent + String(Style::SELECTOR_SEPARATOR_SPACE) + selector;
            }

            return selector;
        }

        static void parseRulesets(
            const std::string&                 source,
            std::size_t                        inStart,
            std::size_t                        inEnd,
            const String&                      inParent,
            Program&                           outProgram,
            std::uint32_t&                     outOrder,
            std::unordered_map<String, String> inVariables
        )
        {
            std::size_t index = inStart;
            while (index < inEnd)
            {
                skipSpace(source, index);

                if (index >= inEnd || source[index] == Style::RULESET_CLOSING)
                {
                    break;
                }

                if (source[index] == Style::AT_KEYWORD)
                {
                    const std::size_t at = index;
                    while (index < inEnd && source[index] != Style::COMMAND_ENDING &&
                           source[index] != Style::RULESET_OPENING)
                    {
                        ++index;
                    }

                    const String atHeader = String(source.substr(at, index - at)).trim();

                    if (index < inEnd && source[index] == Style::RULESET_OPENING)
                    {
                        int depth = 1;

                        ++index;

                        const std::size_t bodyStart = index;
                        while (index < inEnd && depth > 0)
                        {
                            if (source[index] == Style::RULESET_OPENING)
                            {
                                ++depth;
                            }

                            if (source[index] == Style::RULESET_CLOSING)
                            {
                                --depth;
                            }

                            ++index;
                        }

                        if (atHeader.startsWith(Style::KEYFRAMES_KEYWORD))
                        {
                            const String name = atHeader.substr(String(Style::KEYFRAMES_KEYWORD).size()).trim();

                            if (!name.isEmpty())
                            {
                                Program           inner;
                                std::uint32_t     innerOrder = 0;
                                const std::size_t bodyEnd    = index > bodyStart ? index - 1 : bodyStart;

                                parseRulesets(source, bodyStart, bodyEnd, String(), inner, innerOrder, inVariables);

                                for (const Rule& rule : inner.rules)
                                {
                                    if (rule.selectors.empty() || rule.selectors[0].parts.empty())
                                    {
                                        continue;
                                    }

                                    const String token = rule.selectors[0].parts[0].tag.trim().toLower();
                                    Keyframe     frame;
                                    bool         bOffset = false;

                                    frame.properties = rule.properties;

                                    if (token.equals(Style::KEYFRAMES_FROM_KEYWORD))
                                    {
                                        frame.offset = 0.0f;
                                        bOffset      = true;
                                    }

                                    if (token.equals(Style::KEYFRAMES_TO_KEYWORD))
                                    {
                                        frame.offset = 1.0f;
                                        bOffset      = true;
                                    }

                                    if (token.endsWith(Size::PERCENTAGE_UNIT))
                                    {
                                        frame.offset =
                                            Xml::parseFloat(token.substr(0, token.size() - 1), 0.0f) / 100.0f;

                                        bOffset = true;
                                    }

                                    if (!bOffset)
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
                                    { return inLeft.offset < inRight.offset; }
                                );
                            }
                        }
                    }

                    if (index < inEnd && source[index] != Style::RULESET_OPENING)
                    {
                        ++index;
                    }

                    continue;
                }

                const std::size_t open = source.find(Style::RULESET_OPENING, index);

                if (open == std::string::npos || open >= inEnd)
                {
                    break;
                }

                const std::size_t statement = source.find(Style::COMMAND_ENDING, index);

                if (statement != std::string::npos && statement < open)
                {
                    const String      decl  = String(source.substr(index, statement - index)).trim();
                    const std::size_t colon = decl.find(String(Style::COMMAND_SPERATOR));

                    if (colon != String::npos)
                    {
                        const String name  = decl.substr(0, colon).trim();
                        const String value = substituteVars(decl.substr(colon + 1).trim(), inVariables);

                        if (name.startsWith(String(Style::VARIABLE_KEYWORD)) && !value.isEmpty())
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
                    if (source[close] == Style::RULESET_OPENING)
                    {
                        ++depth;
                    }

                    if (source[close] == Style::RULESET_CLOSING)
                    {
                        --depth;
                    }

                    ++close;
                }

                const String              header    = String(source.substr(index, open - index));
                const String              body      = String(source.substr(open + 1, (close - 1) - (open + 1)));
                const std::vector<String> selectors = header.split(String(Style::SELECTOR_SEPARATOR_COMMA));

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
            Program           program;
            const std::string source = stripComments(inSource).toStandard();
            std::uint32_t     order  = 0;

            parseRulesets(source, 0, source.size(), String(), program, order, std::unordered_map<String, String>());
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

                    const SimpleSelector& last   = selector.parts.back();
                    bool                  bKeyed = false;

                    if (!last.tag.isEmpty() && !last.tag.equals(String(Style::INCLUSIVE_SELECTOR)))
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

            if (lower.equals(
                    Size::AUTO_KEYWORD,
                    Size::NONE_KEYWORD,
                    Size::INHERIT_KEYWORD,
                    Size::UNSET_KEYWORD,
                    Size::INITIAL_KEYWORD
                ))
            {
                return Length();
            }

            Length length;
            length.source = value;

            return length;
        }

        float resolveLength(
            const Length& inLength, float inParent, bool bParentDefinite, float inFontSize, const Vec2& inViewport
        )
        {
            if (inLength.isAuto())
            {
                return -1.0f;
            }

            if (inLength.bCached && inLength.bCachedDefinite == bParentDefinite && inLength.parent == inParent &&
                inLength.font == inFontSize && inLength.viewport == inViewport)
            {
                return inLength.px;
            }

            if (!bParentDefinite && inLength.source.contains(Size::PERCENTAGE_UNIT))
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

            const std::vector<String> parts = path.split(String(Style::CLASS_SELECTOR));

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
                            rest += String(Style::CLASS_SELECTOR);
                        }

                        rest += parts[index];
                        key += String(Style::CLASS_SELECTOR);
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

        static String expandRefs(const String& inValue, const Document& inDocument, const Frame& inFrame, NodeId inId)
        {
            std::string result = inValue.toStandard();
            while (true)
            {
                const String      opening = String(Style::REFERENCE_KEYWORD) + Size::FUNCTION_PARAMS_OPENING;
                const std::size_t at      = result.find(opening.toStandard());

                if (at == std::string::npos)
                {
                    break;
                }

                std::size_t close = at + opening.size();
                int         depth = 1;

                if (close >= result.size() || result[close - 1] != Size::FUNCTION_PARAMS_OPENING)
                {
                    break;
                }

                while (close < result.size() && depth > 0)
                {
                    if (result[close] == Size::FUNCTION_PARAMS_OPENING)
                    {
                        ++depth;
                    }

                    if (result[close] == Size::FUNCTION_PARAMS_CLOSING)
                    {
                        --depth;
                    }

                    ++close;
                }

                const std::string path = result.substr(
                    at + opening.size(),
                    (close > at + opening.size() + 1 ? (close - 1) - (at + opening.size()) : 0)
                );

                const String resolved = resolveRefPath(inDocument, inFrame, inId, String(path).trim());

                result.replace(at, close - at, resolved.toStandard());
            }

            return String(result);
        }

        static float parseBlur(const String& inValue)
        {
            const String value = inValue.trim().toLower();

            if (value.isEmpty() || value.equals(Style::FILTER_TYPE_NONE))
            {
                return 0.0f;
            }

            float             blur    = 0.0f;
            const std::string source  = value.toStandard();
            const String      opening = String(Style::FILTER_BLUR_KEYWORD) + Size::FUNCTION_PARAMS_OPENING;
            std::size_t       index   = 0;
            while (index < source.size())
            {
                const std::size_t at = source.find(opening.toStandard(), index);

                if (at == std::string::npos)
                {
                    break;
                }

                std::size_t close = at + opening.size();
                int         depth = 1;
                while (close < source.size() && depth > 0)
                {
                    if (source[close] == Size::FUNCTION_PARAMS_OPENING)
                    {
                        ++depth;
                    }

                    if (source[close] == Size::FUNCTION_PARAMS_CLOSING)
                    {
                        --depth;
                    }

                    ++close;
                }

                const String arg(source.substr(
                    at + opening.size(),
                    close > at + opening.size() + 1 ? (close - 1) - (at + opening.size()) : 0
                ));

                Size        size;
                const float radius = (std::max)(0.0f, size.parse(arg.trim(), SizeDirection::Horizontal));

                blur  = std::sqrt((blur * blur) + (radius * radius));
                index = close;
            }

            return blur;
        }

        static bool hasClass(const String& inList, const String& inClass)
        {
            const std::vector<String> parts = inList.split(String(Style::CLASS_SEPARATOR));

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
            if (!inSelector.tag.isEmpty() && !inSelector.tag.equals(String(Style::INCLUSIVE_SELECTOR)) &&
                !inDocument.tag[inId].equals(inSelector.tag))
            {
                return false;
            }

            if (inSelector.bIsHovering && !isHoverTarget(inFrame, inId))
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

        static bool matchSelector(
            const Document& inDocument, const Frame& inFrame, NodeId inId, const Selector& inSelector
        )
        {
            if (inSelector.parts.empty())
            {
                return false;
            }

            NodeId    current = inId;
            const int last    = static_cast<int>(inSelector.parts.size()) - 1;

            if (!matchSimple(inDocument, inFrame, current, inSelector.parts[static_cast<std::size_t>(last)]))
            {
                return false;
            }

            current = inFrame.parent[current];

            for (int index = last - 1; index >= 0; --index)
            {
                bool bFound = false;

                if (inId < inDocument.grafted.size() && inDocument.grafted[inId] != 0 &&
                    matchSimple(inDocument, inFrame, inId, inSelector.parts[static_cast<std::size_t>(index)]))
                {
                    bFound  = true;
                    current = inFrame.parent[inId];
                }

                while (!bFound && current != InvalidNode)
                {
                    if (matchSimple(inDocument, inFrame, current, inSelector.parts[static_cast<std::size_t>(index)]))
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
            const std::string   source = inValue.trim().toStandard();
            std::string         token;
            int                 depth = 0;
            auto                flush = [&]()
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
                if (character == Size::FUNCTION_PARAMS_OPENING)
                {
                    ++depth;
                }

                if (character == Size::FUNCTION_PARAMS_CLOSING)
                {
                    depth = (std::max)(0, depth - 1);
                }

                if ((character == Style::ONELINE_SEPARATOR || character == '\t') && depth == 0)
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
            Computed& outStyle, const String& inName, const String& inValue, float inParentFont, const Vec2& inViewport
        )
        {
            const String value = inValue.trim().toLower();

            if (inName.equals(Style::DISPLAY_ATTRIBUTE_NAME))
            {
                outStyle.display = Display::Block;

                if (value.equals(Style::DISPLAY_TYPE_FLEX))
                {
                    outStyle.display = Display::Flex;
                }

                if (value.equals(Style::DISPLAY_TYPE_NONE))
                {
                    outStyle.display = Display::None;
                }

                if (value.equals(Style::DISPLAY_TYPE_CONTENTS))
                {
                    outStyle.display = Display::Contents;
                }

                return;
            }

            if (inName.equals(Style::FLEX_DIRECTION_ATTRIBUTE_NAME))
            {
                outStyle.flexDirection =
                    value.equals(Style::FLEX_DIRECTION_TYPE_ROW) ? FlexDirection::Row : FlexDirection::Column;

                return;
            }

            if (inName.equals(Style::POSITION_ATTRIBUTE_NAME))
            {
                outStyle.position =
                    value.equals(Style::POSITION_TYPE_ABSOLUTE) ? Position::Absolute : Position::Relative;

                return;
            }

            if (inName.equals(Style::POSITION_TOP_ATTRIBUTE_NAME))
            {
                outStyle.top = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::POSITION_RIGHT_ATTRIBUTE_NAME))
            {
                outStyle.right = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::POSITION_BOTTOM_ATTRIBUTE_NAME))
            {
                outStyle.bottom = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::POSITION_LEFT_ATTRIBUTE_NAME))
            {
                outStyle.left = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::OVERFLOW_ATTRIBUTE_NAME))
            {
                outStyle.overflow = value.equals(Style::OVERFLOW_TYPE_HIDDEN) ? Overflow::Hidden : Overflow::Visible;

                return;
            }

            if (inName.equals(Style::WIDTH_ATTRIBUTE_NAME))
            {
                outStyle.width = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::HEIGHT_ATTRIBUTE_NAME))
            {
                outStyle.height = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::GAP_ATTRIBUTE_NAME))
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

            if (inName.equals(Style::FLEX_GROW_ATTRIBUTE_NAME))
            {
                outStyle.flexGrow = Xml::parseFloat(value, 0.0f);

                return;
            }

            if (inName.equals(Style::PADDING_ATTRIBUTE_NAME))
            {
                applyEdges(outStyle.padding, inValue);

                return;
            }

            if (inName.equals(Style::PADDING_TOP_ATTRIBUTE_NAME))
            {
                outStyle.padding.top = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::PADDING_RIGHT_ATTRIBUTE_NAME))
            {
                outStyle.padding.right = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::PADDING_BOTTOM_ATTRIBUTE_NAME))
            {
                outStyle.padding.bottom = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::PADDING_LEFT_ATTRIBUTE_NAME))
            {
                outStyle.padding.left = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::MARGIN_ATTRIBUTE_NAME))
            {
                applyEdges(outStyle.margin, inValue);

                return;
            }

            if (inName.equals(Style::MARGIN_TOP_ATTRIBUTE_NAME))
            {
                outStyle.margin.top = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::MARGIN_RIGHT_ATTRIBUTE_NAME))
            {
                outStyle.margin.right = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::MARGIN_BOTTOM_ATTRIBUTE_NAME))
            {
                outStyle.margin.bottom = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::MARGIN_LEFT_ATTRIBUTE_NAME))
            {
                outStyle.margin.left = parseLength(inValue);

                return;
            }

            if (inName.equals(Style::FOREGROUND_COLOR_ATTRIBUTE_NAME))
            {
                outStyle.color = Color::toRgba(inValue);

                return;
            }

            if (inName.equals(Style::BACKGROUND_ATTRIBUTE_NAME, Style::BACKGROUND_COLOR_ATTRIBUTE_NAME))
            {
                outStyle.background = Color::toRgba(inValue);

                return;
            }

            auto applyBorder = [&](bool bTop, bool bRight, bool bBottom, bool bLeft)
            {
                float       width = 0.0f;
                Color::Rgba color(0, 0, 0, 255);
                bool        bNone = false;

                for (const String& token : inValue.trim().split(String(Style::ONELINE_SEPARATOR)))
                {
                    const String part = token.trim();

                    if (part.isEmpty())
                    {
                        continue;
                    }

                    const String lower = part.toLower();

                    if (lower.equals(Style::BORDER_STYLE_TYPE_NONE, Style::BORDER_STYLE_TYPE_HIDDEN))
                    {
                        bNone = true;

                        continue;
                    }

                    if (lower.equals(
                            Style::BORDER_STYLE_TYPE_SOLID,
                            Style::BORDER_STYLE_TYPE_DASHED,
                            Style::BORDER_STYLE_TYPE_DOTTED,
                            Style::BORDER_STYLE_TYPE_DOUBLE
                        ))
                    {
                        continue;
                    }

                    if (part.startsWith(String(Style::HEX_KEYWORD)) || lower.startsWith(Style::RGB_KEYWORD))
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

            if (inName.equals(Style::BORDER_ATTRIBUTE_NAME))
            {
                applyBorder(true, true, true, true);

                return;
            }

            if (inName.equals(Style::BORDER_TOP_ATTRIBUTE_NAME))
            {
                applyBorder(true, false, false, false);

                return;
            }

            if (inName.equals(Style::BORDER_RIGHT_ATTRIBUTE_NAME))
            {
                applyBorder(false, true, false, false);

                return;
            }

            if (inName.equals(Style::BORDER_BOTTOM_ATTRIBUTE_NAME))
            {
                applyBorder(false, false, true, false);

                return;
            }

            if (inName.equals(Style::BORDER_LEFT_ATTRIBUTE_NAME))
            {
                applyBorder(false, false, false, true);

                return;
            }

            if (inName.equals(Style::FONT_SIZE_ATTRIBUTE_NAME))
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

            if (inName.equals(Style::FONT_FAMILY_ATTRIBUTE_NAME))
            {
                outStyle.fontFamily = inValue.trim();

                return;
            }

            if (inName.equals(Style::Z_INDEX_ATTRIBUTE_NAME))
            {
                outStyle.zIndex = Xml::parseInt(value, 0);

                return;
            }

            if (inName.equals(Style::BACKDROP_FILTER_ATTRIBUTE_NAME))
            {
                outStyle.backdropBlur = parseBlur(inValue);

                return;
            }

            if (inName.equals(Style::ESCAPE_ATTRIBUTE_NAME))
            {
                outStyle.bEscape = Xml::parseBool(value, false);

                return;
            }

            if (inName.equals(Style::CURSOR_ATTRIBUTE_NAME))
            {
                outStyle.cursor = WindowCursor::Default;

                if (value.equals(Style::CURSOR_TYPE_POINTER))
                {
                    outStyle.cursor = WindowCursor::Pointer;
                }

                if (value.equals(Style::CURSOR_TYPE_TEXT))
                {
                    outStyle.cursor = WindowCursor::Text;
                }

                if (value.equals(Style::CURSOR_TYPE_NONE))
                {
                    outStyle.cursor = WindowCursor::None;
                }

                return;
            }

            if (inName.equals(Style::OPACITY_ATTRIBUTE_NAME))
            {
                outStyle.opacity = std::max(0.0f, std::min(1.0f, Xml::parseFloat(value, 1.0f)));

                return;
            }

            if (inName.equals(Style::ANIMATION_ATTRIBUTE_NAME))
            {
                bool bDuration = false;

                for (const String& token : inValue.split(String(Style::ONELINE_SEPARATOR)))
                {
                    const String part = token.trim().toLower();

                    if (part.isEmpty())
                    {
                        continue;
                    }

                    if (part.endsWith(Size::MILLISECOND_UNIT) ||
                        (part.endsWith(Size::SECOND_UNIT) && !part.endsWith(Size::MILLISECOND_UNIT)))
                    {
                        const float ms = part.endsWith(Size::MILLISECOND_UNIT)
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

                    if (part.equals(
                            Style::EASING_TYPE_EASE,
                            Style::EASING_TYPE_LINEAR,
                            Style::EASING_TYPE_EASE_IN,
                            Style::EASING_TYPE_EASE_OUT,
                            Style::EASING_TYPE_EASE_IN_OUT
                        ) ||
                        part.startsWith(Style::EASING_CUBIC_BEZIER_KEYWORD))
                    {
                        continue;
                    }

                    if (part.equals(Style::ANIMATION_ITERATION_INFINITE))
                    {
                        outStyle.animationIterations = -1;

                        continue;
                    }

                    if (part.equals(Style::ANIMATION_FILL_TYPE_FORWARDS, Style::ANIMATION_FILL_TYPE_BOTH))
                    {
                        outStyle.bAnimationForwards = true;

                        continue;
                    }

                    if (part.equals(Style::ANIMATION_NAME_NONE))
                    {
                        outStyle.animationName = String();

                        continue;
                    }

                    if (part.equals(
                            Style::ANIMATION_DIRECTION_TYPE_NORMAL,
                            Style::ANIMATION_DIRECTION_TYPE_REVERSE,
                            Style::ANIMATION_DIRECTION_TYPE_ALTERNATE,
                            Style::ANIMATION_DIRECTION_TYPE_ALTERNATE_REVERSE,
                            Style::ANIMATION_PLAY_STATE_TYPE_PAUSED,
                            Style::ANIMATION_PLAY_STATE_TYPE_RUNNING,
                            Style::ANIMATION_FILL_TYPE_BACKWARDS
                        ))
                    {
                        continue;
                    }

                    outStyle.animationName = token.trim();
                }

                return;
            }

            if (inName.equals(Style::ANIMATION_NAME_ATTRIBUTE_NAME))
            {
                outStyle.animationName = value.equals(Style::ANIMATION_NAME_NONE) ? String() : inValue.trim();

                return;
            }

            if (inName.equals(Style::ANIMATION_DURATION_ATTRIBUTE_NAME))
            {
                outStyle.animationDuration = value.endsWith(Size::MILLISECOND_UNIT)
                                                 ? Xml::parseFloat(value.substr(0, value.size() - 2), 0.0f)
                                                 : Xml::parseFloat(value.substr(0, value.size() - 1), 0.0f) * 1000.0f;

                return;
            }

            if (inName.equals(Style::TRANSITION_ATTRIBUTE_NAME))
            {
                bool bDuration = false;

                for (const String& token : inValue.split(String(Style::ONELINE_SEPARATOR)))
                {
                    const String part = token.trim().toLower();

                    if (part.isEmpty())
                    {
                        continue;
                    }

                    if (part.endsWith(Size::MILLISECOND_UNIT) ||
                        (part.endsWith(Size::SECOND_UNIT) && !part.endsWith(Size::MILLISECOND_UNIT)))
                    {
                        const float ms = part.endsWith(Size::MILLISECOND_UNIT)
                                             ? Xml::parseFloat(part.substr(0, part.size() - 2), 0.0f)
                                             : Xml::parseFloat(part.substr(0, part.size() - 1), 0.0f) * 1000.0f;

                        if (!bDuration)
                        {
                            outStyle.transitionDuration = ms;
                            bDuration                   = true;
                        }

                        continue;
                    }

                    if (part.equals(
                            Style::EASING_TYPE_EASE,
                            Style::EASING_TYPE_LINEAR,
                            Style::EASING_TYPE_EASE_IN,
                            Style::EASING_TYPE_EASE_OUT,
                            Style::EASING_TYPE_EASE_IN_OUT
                        ) ||
                        part.startsWith(Style::EASING_CUBIC_BEZIER_KEYWORD))
                    {
                        continue;
                    }

                    outStyle.transitionProperty = part;
                }

                return;
            }
        }

        static Computed compute(Document& inDocument, Frame& inFrame, NodeId inId, const Program& inProgram)
        {
            Computed     computed;
            float        parentFont = computed.fontSize;
            const NodeId owner      = inFrame.parent[inId];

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
                outIds              = inProgram.universal;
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

                const std::vector<String> classes = inDocument.className[inNode].split(String(Style::CLASS_SEPARATOR));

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

                if (inId < outDocument.className.size() && outDocument.hasClass(inId, "victory"))
                {
                    Log::info(
                        "restyle victory class '%s' display %u -> %u changed %d",
                        outDocument.className[inId].toChar(),
                        static_cast<unsigned>(previous.display),
                        static_cast<unsigned>(next.display),
                        next == previous ? 0 : 1
                    );
                }

                if (!(next == previous))
                {
                    Motion&      motion = outFrame.motion[inId];
                    const String trans  = next.transitionProperty.toLower();
                    const bool   bTrans = next.transitionDuration > 0.0f;
                    const auto   covers = [&](const char* inName)
                    {
                        return bTrans && (trans.isEmpty() || trans.equals(Style::TRANSITION_PROPERTY_ALL) ||
                                          trans.contains(inName));
                    };

                    if (covers(Style::OPACITY_ATTRIBUTE_NAME) && next.opacity != previous.opacity)
                    {
                        motion.fromOpacity   = previous.opacity;
                        motion.toOpacity     = next.opacity;
                        motion.bTransOpacity = true;
                        motion.transElapsed  = 0.0f;
                    }

                    if (covers(Style::BACKGROUND_ATTRIBUTE_NAME) && !(next.background == previous.background))
                    {
                        motion.fromBg       = previous.background;
                        motion.toBg         = next.background;
                        motion.bTransBg     = true;
                        motion.transElapsed = 0.0f;
                    }

                    if (covers(Style::FOREGROUND_COLOR_ATTRIBUTE_NAME) && !(next.color == previous.color) &&
                        !trans.contains(Style::BACKGROUND_ATTRIBUTE_NAME))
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
                    const bool bInherit = next.color != previous.color || next.fontSize != previous.fontSize ||
                                          !(next.fontFamily == previous.fontFamily) ||
                                          next.display != previous.display || next.zIndex != previous.zIndex;

                    if (bInherit)
                    {
                        outFrame.eachChild(inId, [&](NodeId child) { outFrame.mark(child, DirtyBit::Style); });
                    }
                }
            }

            outFrame.eachChild(inId, [&](NodeId child) { walkStyle(outDocument, outFrame, child, inProgram); });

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

            const float span  = next->offset - previous->offset;
            const float local = span <= 0.0f ? 1.0f : (inT - previous->offset) / span;

            if (inName.equals(Style::OPACITY_ATTRIBUTE_NAME))
            {
                const float from = Xml::parseFloat(previous->properties.at(inName), 0.0f);
                const float to   = Xml::parseFloat(next->properties.at(inName), 1.0f);

                return String(from + (to - from) * easeInOut(local));
            }

            if (inName.equals(
                    Style::FOREGROUND_COLOR_ATTRIBUTE_NAME,
                    Style::BACKGROUND_ATTRIBUTE_NAME,
                    Style::BACKGROUND_COLOR_ATTRIBUTE_NAME
                ))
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

            const float ms    = inDelta;
            bool        bBusy = false;

            for (NodeId id = 1; id < outFrame.size(); ++id)
            {
                if (!outFrame.alive(id) || id >= outFrame.style.size() || id >= outFrame.motion.size())
                {
                    continue;
                }

                Computed& style  = outFrame.style[id];
                Motion&   motion = outFrame.motion[id];
                bool      bPaint = false;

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
                            const float total =
                                style.animationDuration * static_cast<float>(std::max(1, style.animationIterations));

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
                        const String opacity = keyframeValue(found->second, t, Style::OPACITY_ATTRIBUTE_NAME);

                        if (!opacity.isEmpty())
                        {
                            const float next = std::max(0.0f, std::min(1.0f, Xml::parseFloat(opacity, style.opacity)));

                            if (next != style.opacity)
                            {
                                style.opacity = next;
                                bPaint        = true;
                            }
                        }

                        const String background =
                            keyframeValue(found->second, t, Style::BACKGROUND_COLOR_ATTRIBUTE_NAME);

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

                if (style.transitionDuration > 0.0f && (motion.bTransOpacity || motion.bTransBg || motion.bTransColor))
                {
                    motion.transElapsed += ms;
                    const float t =
                        easeInOut(std::max(0.0f, std::min(1.0f, motion.transElapsed / style.transitionDuration)));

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
