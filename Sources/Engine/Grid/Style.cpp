#include "Chicane/Grid/Style.reflected.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <utility>

#include "Chicane/Box/Font.hpp"

#include "Chicane/Core/Math.hpp"

#include "Chicane/Grid/Component.hpp"
#include "Chicane/Grid/Component/Viewport.hpp"

namespace Chicane
{
    namespace Grid
    {
        static bool parseInteger(const String& inValue, int& outValue)
        {
            if (inValue.isEmpty())
            {
                return false;
            }

            const char* begin = inValue.toChar();
            char*       end   = nullptr;
            const long  value = std::strtol(begin, &end, 10);

            if (end == begin || *end != '\0')
            {
                return false;
            }

            outValue = static_cast<int>(value);

            return true;
        }

        static bool parseAnPlusB(String inArgument, int& outStep, int& outOffset)
        {
            String compact;

            for (std::size_t index = 0; index < inArgument.size(); index++)
            {
                const char character = inArgument.at(index);

                if (character != Style::SELECTOR_SEPARATOR_SPACE && character != Style::PSEUDO_ARGUMENT_TAB)
                {
                    compact.append(character);
                }
            }

            if (compact.equals(Style::PSEUDO_ODD_KEYWORD))
            {
                outStep   = Style::PSEUDO_ODD_STEP;
                outOffset = Style::PSEUDO_ODD_OFFSET;

                return true;
            }

            if (compact.equals(Style::PSEUDO_EVEN_KEYWORD))
            {
                outStep   = Style::PSEUDO_EVEN_STEP;
                outOffset = Style::PSEUDO_EVEN_OFFSET;

                return true;
            }

            if (compact.isEmpty())
            {
                return false;
            }

            const std::size_t stepMark = compact.find(Style::PSEUDO_STEP_MARK);

            if (stepMark == String::npos)
            {
                outStep = Style::PSEUDO_ZERO_STEP;

                return parseInteger(compact, outOffset);
            }

            const String head = compact.substr(0, stepMark);
            const String tail = compact.substr(stepMark + 1);

            const bool bHeadEmptyOrHeadMatchesPseudoStepPlus =
                static_cast<bool>(head.isEmpty() || head.equals(Style::PSEUDO_STEP_PLUS));

            if (bHeadEmptyOrHeadMatchesPseudoStepPlus)
            {
                outStep = Style::PSEUDO_SINGLE_STEP;
            }

            const bool bHeadMatchesPseudoStepMinus =
                !bHeadEmptyOrHeadMatchesPseudoStepPlus && (head.equals(Style::PSEUDO_STEP_MINUS));

            if (bHeadMatchesPseudoStepMinus)
            {
                outStep = Style::PSEUDO_NEGATIVE_STEP;
            }

            const bool bNotParseInteger = !bHeadEmptyOrHeadMatchesPseudoStepPlus && !bHeadMatchesPseudoStepMinus &&
                                          (!parseInteger(head, outStep));

            if (bNotParseInteger)
            {
                return false;
            }

            if (tail.isEmpty())
            {
                outOffset = Style::PSEUDO_ZERO_OFFSET;

                return true;
            }

            return parseInteger(tail, outOffset);
        }

        static bool startsWithToken(const String& inValue, std::size_t inAt, const char* inToken)
        {
            const std::size_t length = std::strlen(inToken);

            if (inAt + length > inValue.size() || !inValue.substr(inAt, length).equals(inToken))
            {
                return false;
            }

            if (inAt + length == inValue.size())
            {
                return true;
            }

            const char next = inValue.at(inAt + length);

            return next == Style::PSEUDO_CLASS_SELECTOR || next == Style::CLASS_SELECTOR ||
                   next == Style::ID_SELECTOR || next == Style::SELECTOR_SEPARATOR_SPACE ||
                   next == Style::SELECTOR_SEPARATOR_COMMA;
        }

        static bool findSiblingPseudo(
            const String& inSelector, std::size_t& outAt, std::size_t& outLength, StyleSiblingSelector& outSelector
        )
        {
            outAt = String::npos;

            const auto consider = [&](std::size_t inAt, std::size_t inLength, const StyleSiblingSelector& inSelector)
            {
                if (inAt < outAt)
                {
                    outAt       = inAt;
                    outLength   = inLength;
                    outSelector = inSelector;
                }
            };

            for (std::size_t index = 0; index < inSelector.size(); index++)
            {
                if (inSelector.at(index) != Style::PSEUDO_CLASS_SELECTOR)
                {
                    continue;
                }

                StyleSiblingSelector selector;

                if (startsWithToken(inSelector, index, Style::PSEUDO_FIRST_CHILD))
                {
                    consider(index, std::strlen(Style::PSEUDO_FIRST_CHILD), selector);

                    continue;
                }

                if (startsWithToken(inSelector, index, Style::PSEUDO_LAST_CHILD))
                {
                    selector.flags |= StyleSiblingFlags::FromEnd;
                    consider(index, std::strlen(Style::PSEUDO_LAST_CHILD), selector);

                    continue;
                }

                if (startsWithToken(inSelector, index, Style::PSEUDO_FIRST_OF_TYPE))
                {
                    selector.flags |= StyleSiblingFlags::OfType;
                    consider(index, std::strlen(Style::PSEUDO_FIRST_OF_TYPE), selector);

                    continue;
                }

                if (startsWithToken(inSelector, index, Style::PSEUDO_LAST_OF_TYPE))
                {
                    selector.flags |= StyleSiblingFlags::OfType;
                    selector.flags |= StyleSiblingFlags::FromEnd;
                    consider(index, std::strlen(Style::PSEUDO_LAST_OF_TYPE), selector);

                    continue;
                }

                const char* nthTokens[]      = {Style::PSEUDO_NTH_CHILD, Style::PSEUDO_NTH_OF_TYPE};
                const bool  bIsOfTypeToken[] = {false, true};

                for (std::size_t token = 0; token < 2; token++)
                {
                    const std::size_t tokenLength = std::strlen(nthTokens[token]);

                    if (index + tokenLength > inSelector.size() ||
                        !inSelector.substr(index, tokenLength).equals(nthTokens[token]))
                    {
                        continue;
                    }

                    const std::size_t close =
                        inSelector.toStandard().find(Style::PSEUDO_ARGUMENT_CLOSE, index + tokenLength);

                    if (close == std::string::npos)
                    {
                        continue;
                    }

                    const String argument = inSelector.substr(index + tokenLength, close - (index + tokenLength));

                    if (!parseAnPlusB(argument, selector.step, selector.offset))
                    {
                        continue;
                    }

                    ((bIsOfTypeToken[token]) ? (selector.flags |= StyleSiblingFlags::OfType)
                                             : (selector.flags &= ~StyleSiblingFlags::OfType));

                    consider(index, close - index + 1, selector);
                }
            }

            return outAt != String::npos;
        }

        ComponentStatus Style::sConsumePseudoClasses(String& ioSelector, std::vector<StyleSiblingSelector>* outSiblings)
        {
            ComponentStatus status = ComponentStatus::None;

            while (true)
            {
                const StylePseudoClass* stateMatch = nullptr;
                std::size_t             stateAt    = String::npos;

                for (const StylePseudoClass& entry : PSEUDO_CLASSES)
                {
                    const std::size_t found = ioSelector.find(entry.token);

                    if (found != String::npos && (stateAt == String::npos || found < stateAt))
                    {
                        stateAt    = found;
                        stateMatch = &entry;
                    }
                }

                std::size_t          siblingAt     = String::npos;
                std::size_t          siblingLength = 0;
                StyleSiblingSelector sibling;
                const bool           bSibling = findSiblingPseudo(ioSelector, siblingAt, siblingLength, sibling);

                if (!stateMatch && !bSibling)
                {
                    break;
                }

                if (stateMatch && (!bSibling || stateAt <= siblingAt))
                {
                    status |= stateMatch->status;
                    ioSelector =
                        ioSelector.substr(0, stateAt) + ioSelector.substr(stateAt + std::strlen(stateMatch->token));

                    continue;
                }

                if (outSiblings)
                {
                    outSiblings->push_back(sibling);
                }

                ioSelector = ioSelector.substr(0, siblingAt) + ioSelector.substr(siblingAt + siblingLength);
            }

            return status;
        }

        bool Style::sHasPseudoClass(const String& inSelector)
        {
            for (const StylePseudoClass& entry : PSEUDO_CLASSES)
            {
                if (inSelector.contains(entry.token))
                {
                    return true;
                }
            }

            return inSelector.contains(Style::PSEUDO_FIRST_CHILD) || inSelector.contains(Style::PSEUDO_LAST_CHILD) ||
                   inSelector.contains(Style::PSEUDO_FIRST_OF_TYPE) ||
                   inSelector.contains(Style::PSEUDO_LAST_OF_TYPE) || inSelector.contains(Style::PSEUDO_NTH_CHILD) ||
                   inSelector.contains(Style::PSEUDO_NTH_OF_TYPE);
        }

        bool Style::sCoversProperty(const String& inProperty, const String& inTarget)
        {
            auto contains = [](const String& inProperty, const String& inTarget) -> bool
            {
                if (inProperty.equals(inTarget))
                {
                    return true;
                }

                if (inProperty.equals(PADDING_ATTRIBUTE_NAME))
                {
                    return inTarget.equals(PADDING_TOP_ATTRIBUTE_NAME) ||
                           inTarget.equals(PADDING_RIGHT_ATTRIBUTE_NAME) ||
                           inTarget.equals(PADDING_BOTTOM_ATTRIBUTE_NAME) ||
                           inTarget.equals(PADDING_LEFT_ATTRIBUTE_NAME);
                }

                if (inProperty.equals(MARGIN_ATTRIBUTE_NAME))
                {
                    return inTarget.equals(MARGIN_TOP_ATTRIBUTE_NAME) || inTarget.equals(MARGIN_RIGHT_ATTRIBUTE_NAME) ||
                           inTarget.equals(MARGIN_BOTTOM_ATTRIBUTE_NAME) || inTarget.equals(MARGIN_LEFT_ATTRIBUTE_NAME);
                }

                if (inProperty.equals(GAP_ATTRIBUTE_NAME))
                {
                    return inTarget.equals(GAP_TOP_ATTRIBUTE_NAME) || inTarget.equals(GAP_RIGHT_ATTRIBUTE_NAME) ||
                           inTarget.equals(GAP_BOTTOM_ATTRIBUTE_NAME) || inTarget.equals(GAP_LEFT_ATTRIBUTE_NAME);
                }

                if (inProperty.equals(BORDER_WIDTH_ATTRIBUTE_NAME))
                {
                    return inTarget.equals(BORDER_TOP_WIDTH_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_RIGHT_WIDTH_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_BOTTOM_WIDTH_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_LEFT_WIDTH_ATTRIBUTE_NAME);
                }

                if (inProperty.equals(BORDER_COLOR_ATTRIBUTE_NAME))
                {
                    return inTarget.equals(BORDER_TOP_COLOR_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_RIGHT_COLOR_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_BOTTOM_COLOR_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_LEFT_COLOR_ATTRIBUTE_NAME);
                }

                if (inProperty.equals(BORDER_TOP_ATTRIBUTE_NAME))
                {
                    return inTarget.equals(BORDER_TOP_WIDTH_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_TOP_COLOR_ATTRIBUTE_NAME);
                }

                if (inProperty.equals(BORDER_RIGHT_ATTRIBUTE_NAME))
                {
                    return inTarget.equals(BORDER_RIGHT_WIDTH_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_RIGHT_COLOR_ATTRIBUTE_NAME);
                }

                if (inProperty.equals(BORDER_BOTTOM_ATTRIBUTE_NAME))
                {
                    return inTarget.equals(BORDER_BOTTOM_WIDTH_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_BOTTOM_COLOR_ATTRIBUTE_NAME);
                }

                if (inProperty.equals(BORDER_LEFT_ATTRIBUTE_NAME))
                {
                    return inTarget.equals(BORDER_LEFT_WIDTH_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_LEFT_COLOR_ATTRIBUTE_NAME);
                }

                if (inProperty.equals(BORDER_ATTRIBUTE_NAME))
                {
                    return inTarget.equals(BORDER_TOP_WIDTH_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_RIGHT_WIDTH_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_BOTTOM_WIDTH_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_LEFT_WIDTH_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_TOP_COLOR_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_RIGHT_COLOR_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_BOTTOM_COLOR_ATTRIBUTE_NAME) ||
                           inTarget.equals(BORDER_LEFT_COLOR_ATTRIBUTE_NAME);
                }

                return false;
            };

            return contains(inProperty, inTarget);
        }

        Style::Style(const StyleRuleset::Properties& inProperties, Component* inParent)
            : Style()
        {
            setParent(inParent);
            setProperties(inProperties);
        }

        Style::Style()
            : display(StyleDisplay::Block),
              zIndex(0.0f),
              width({}),
              height({}),
              flex({}),
              position(StylePosition::Relative),
              align(StyleAlignment::Start),
              margin({}),
              padding({}),
              border({}),
              gap({}),
              overflowX(StyleOverflow::Visible),
              overflowY(StyleOverflow::Visible),
              escape(false),
              radius({}),
              background({}),
              foregroundColor(Color::toRgba(Color::TEXT_COLOR_WHITE)),
              opacity(OPACITY_DEFAULT_VALUE),
              filter({}),
              backdrop({}),
              transform({}),
              translate(Vec2::sZero()),
              rotate(0.0f),
              scale(Vec2::sOne()),
              transformOrigin(Vec2::sZero()),
              font({}),
              letterSpacing(0.0f),
              wordBreak(StyleWordBreak::Normal),
              cursor(WindowCursor::Default),
              transitions({}),
              animation({}),
              m_snapshot()
        {
            display.parseWith(
                [this](const String& inValue)
                {
                    const String value = parseText(inValue);

                    if (value.equals(DISPLAY_TYPE_NONE))
                    {
                        return StyleDisplay::None;
                    }

                    if (value.equals(DISPLAY_TYPE_FLEX))
                    {
                        return StyleDisplay::Flex;
                    }

                    if (value.equals(DISPLAY_TYPE_HIDDEN))
                    {
                        return StyleDisplay::Hidden;
                    }

                    return StyleDisplay::Block;
                }
            );

            zIndex.parseWith([this](const String& inValue) { return parseSize(inValue, SizeDirection::Horizontal); });

            width.parseWith(
                [this](const String& inValue)
                {
                    if (isFillPercent(inValue) && canKeepFillPercent(SizeDirection::Horizontal))
                    {
                        const Component* layoutParent = m_snapshot.parent->getParent();

                        if (layoutParent)
                        {
                            const float share = layoutParent->getRemainingContentSize(m_snapshot.parent).x;

                            if (share > 0.01f)
                            {
                                return share;
                            }
                        }

                        const float current = preservedFillPercent(
                            width.value.get(),
                            hasParent() ? m_snapshot.parent->getSize().x : 0.0f
                        );

                        if (current > 0.01f)
                        {
                            return current;
                        }
                    }

                    return parseSize(inValue, SizeDirection::Horizontal);
                },
                [this](const String& inValue) { return parseSizeLimit(inValue, SizeDirection::Horizontal); }
            );

            height.parseWith(
                [this](const String& inValue)
                {
                    if (isFillPercent(inValue) && canKeepFillPercent(SizeDirection::Vertical))
                    {
                        const Component* layoutParent = m_snapshot.parent->getParent();

                        if (layoutParent)
                        {
                            const float share = layoutParent->getRemainingContentSize(m_snapshot.parent).y;

                            if (share > 0.01f)
                            {
                                return share;
                            }
                        }

                        const float current = preservedFillPercent(
                            height.value.get(),
                            hasParent() ? m_snapshot.parent->getSize().y : 0.0f
                        );

                        if (current > 0.01f)
                        {
                            return current;
                        }
                    }

                    return parseSize(inValue, SizeDirection::Vertical);
                },
                [this](const String& inValue) { return parseSizeLimit(inValue, SizeDirection::Vertical); }
            );

            flex.parseWith(
                [this](const String& inValue)
                {
                    const String value = parseText(inValue);

                    if (value.equals(FLEX_DIRECTION_TYPE_COLUMN))
                    {
                        return StyleFlexDirection::Column;
                    }

                    return StyleFlexDirection::Row;
                },
                [this](const String& inValue)
                {
                    const String value = parseText(inValue);

                    if (value.equals(FLEX_WRAP_TYPE_WRAP))
                    {
                        return StyleFlexWrap::Wrap;
                    }

                    return StyleFlexWrap::NoWrap;
                }
            );

            position.parseWith(
                [this](const String& inValue)
                {
                    const String value = parseText(inValue);

                    if (value.equals(POSITION_TYPE_ABSOLUTE))
                    {
                        return StylePosition::Absolute;
                    }

                    return StylePosition::Relative;
                }
            );

            align.parseWith(
                [this](const String& inValue)
                {
                    std::vector<String> values;

                    for (const String& block : splitOneliner(inValue))
                    {
                        values.push_back(parseText(block));
                    }

                    if (values.empty())
                    {
                        return StyleAlignment::Start;
                    }

                    return toAlignment(values.at(0));
                }
            );

            margin.parseWith([this](const String& inValue, SizeDirection inDirection)
                             { return parseSize(inValue, inDirection); });

            padding.parseWith([this](const String& inValue, SizeDirection inDirection)
                              { return parseSize(inValue, inDirection); });

            border.parseWith(
                [this](const String& inValue, SizeDirection inDirection)
                {
                    const String value = parseText(inValue).trim().toLower();

                    if (value.equals(BORDER_WIDTH_TYPE_THIN))
                    {
                        return 1.0f;
                    }

                    if (value.equals(BORDER_WIDTH_TYPE_MEDIUM))
                    {
                        return 3.0f;
                    }

                    if (value.equals(BORDER_WIDTH_TYPE_THICK))
                    {
                        return 5.0f;
                    }

                    return parseSize(inValue, inDirection);
                },
                [this](const String& inValue) { return parseColor(inValue); },
                [this](const String& inValue) { return parseBorderType(inValue); }
            );

            gap.parseWith([this](const String& inValue, SizeDirection inDirection)
                          { return parseSize(inValue, inDirection); });

            overflowX.parseWith([this](const String& inValue) { return parseOverflow(inValue); });

            overflowY.parseWith([this](const String& inValue) { return parseOverflow(inValue); });

            escape.parseWith(
                [this](const String& inValue)
                {
                    const String value = parseText(inValue);

                    return value.equals("true", "1");
                }
            );

            radius.parseWith(
                [this](const String& inValue, SizeDirection inDirection)
                {
                    Vec2 box = hasParent() ? m_snapshot.parent->getSize() : Vec2::sZero();

                    return parseSize(inValue, inDirection, &box);
                }
            );

            background.parseWith(
                [this](const String& inValue) { return parseColor(inValue); },
                [this](const String& inValue) { return parseText(inValue); }
            );

            foregroundColor.parseWith([this](const String& inValue) { return parseColor(inValue); });

            opacity.parseWith([this](const String& inValue) { return parseSize(inValue, SizeDirection::Horizontal); });

            filter.parseWith([this](const String& inValue) { return parseFilter(inValue); });

            backdrop.parseWith([this](const String& inValue) { return parseFilter(inValue); });

            transform.parseWith([this](const String& inValue) { return parseTransform(inValue); });

            translate.parseWith([this](const String& inValue) { return parseTranslation(inValue); });

            rotate.parseWith([this](const String& inValue) { return parseRotation(inValue); });

            scale.parseWith([this](const String& inValue) { return parseScale(inValue); });

            transformOrigin.parseWith([this](const String& inValue) { return parseTransformOrigin(inValue); });

            font.parseWith(
                [this](const String& inValue) { return parseText(inValue); },
                [this](const String& inValue) { return parseSize(inValue, SizeDirection::Vertical); },
                [this](const String& inValue) { return parseWeight(inValue); }
            );

            letterSpacing.parseWith([this](const String& inValue)
                                    { return parseSize(inValue, SizeDirection::Horizontal); });

            wordBreak.parseWith(
                [this](const String& inValue)
                {
                    const String value = parseText(inValue).trim().toLower();

                    if (value.equals(WORD_BREAK_TYPE_BREAK_ALL))
                    {
                        return StyleWordBreak::BreakAll;
                    }

                    if (value.equals(WORD_BREAK_TYPE_BREAK_WORD))
                    {
                        return StyleWordBreak::BreakWord;
                    }

                    return StyleWordBreak::Normal;
                }
            );

            cursor.parseWith([this](const String& inValue) { return parseCursor(inValue); });
        }

        void Style::setInline(const String& inValue)
        {
            if (inValue.isEmpty())
            {
                return;
            }

            applyProperties(parseDeclarations(inValue));
        }

        void Style::set(const String& inKey, const String& inValue)
        {
            StyleRuleset::Properties properties;
            properties[inKey] = inValue;

            applyProperties(properties);
        }

        bool Style::isDisplay(StyleDisplay inValue) const
        {
            return display.get() == inValue;
        }

        bool Style::isPosition(StylePosition inValue) const
        {
            return position.get() == inValue;
        }

        bool Style::isPositioned() const
        {
            return !position.getRaw().isEmpty();
        }

        bool Style::isClippingOverflow() const
        {
            return overflowX.get() != StyleOverflow::Visible || overflowY.get() != StyleOverflow::Visible;
        }

        float Style::insetLeft() const
        {
            return padding.left.get() + border.paintedLeft();
        }

        float Style::insetRight() const
        {
            return padding.right.get() + border.paintedRight();
        }

        float Style::insetTop() const
        {
            return padding.top.get() + border.paintedTop();
        }

        float Style::insetBottom() const
        {
            return padding.bottom.get() + border.paintedBottom();
        }

        float Style::insetHorizontal() const
        {
            return insetLeft() + insetRight();
        }

        float Style::insetVertical() const
        {
            return insetTop() + insetBottom();
        }

        void Style::setProperties(const StyleRuleset::Properties& inProperties)
        {
            if (inProperties.find(WIDTH_ATTRIBUTE_NAME) == inProperties.end())
            {
                width.value.setRaw(Size::AUTO_KEYWORD);
            }

            if (inProperties.find(HEIGHT_ATTRIBUTE_NAME) == inProperties.end())
            {
                height.value.setRaw(Size::AUTO_KEYWORD);
            }

            if (inProperties.find(CURSOR_ATTRIBUTE_NAME) == inProperties.end())
            {
                cursor.setRaw("");
            }

            applyProperties(inProperties);
        }

        void Style::applyProperties(const StyleRuleset::Properties& inProperties)
        {
            if (inProperties.find(DISPLAY_ATTRIBUTE_NAME) != inProperties.end())
            {
                display.setRaw(inProperties.at(DISPLAY_ATTRIBUTE_NAME));
            }

            if (inProperties.find(Z_INDEX_ATTRIBUTE_NAME) != inProperties.end())
            {
                zIndex.setRaw(inProperties.at(Z_INDEX_ATTRIBUTE_NAME));
            }

            width.setProperties(inProperties, WIDTH_ATTRIBUTE_NAME, MIN_WIDTH_ATTRIBUTE_NAME, MAX_WIDTH_ATTRIBUTE_NAME);
            height.setProperties(
                inProperties,
                HEIGHT_ATTRIBUTE_NAME,
                MIN_HEIGHT_ATTRIBUTE_NAME,
                MAX_HEIGHT_ATTRIBUTE_NAME
            );

            if (inProperties.find(POSITION_ATTRIBUTE_NAME) != inProperties.end())
            {
                position.setRaw(inProperties.at(POSITION_ATTRIBUTE_NAME));
            }

            if (inProperties.find(ALIGNMENT_ATTRIBUTE_NAME) != inProperties.end())
            {
                align.setRaw(inProperties.at(ALIGNMENT_ATTRIBUTE_NAME));
            }

            if (inProperties.find(FOREGROUND_COLOR_ATTRIBUTE_NAME) != inProperties.end())
            {
                foregroundColor.setRaw(inProperties.at(FOREGROUND_COLOR_ATTRIBUTE_NAME));
            }

            if (inProperties.find(OPACITY_ATTRIBUTE_NAME) != inProperties.end())
            {
                opacity.setRaw(inProperties.at(OPACITY_ATTRIBUTE_NAME));
            }

            if (inProperties.find(LETTER_SPACING_ATTRIBUTE_NAME) != inProperties.end())
            {
                letterSpacing.setRaw(inProperties.at(LETTER_SPACING_ATTRIBUTE_NAME));
            }

            if (inProperties.find(WORD_BREAK_ATTRIBUTE_NAME) != inProperties.end())
            {
                wordBreak.setRaw(inProperties.at(WORD_BREAK_ATTRIBUTE_NAME));
            }

            flex.setProperties(inProperties);

            background.setProperties(inProperties);

            font.setProperties(inProperties);

            filter.setProperties(inProperties, FILTER_ATTRIBUTE_NAME);

            backdrop.setProperties(inProperties, BACKDROP_FILTER_ATTRIBUTE_NAME);

            if (inProperties.find(TRANSFORM_ATTRIBUTE_NAME) != inProperties.end())
            {
                transform.setRaw(inProperties.at(TRANSFORM_ATTRIBUTE_NAME));
            }

            if (inProperties.find(TRANSLATE_ATTRIBUTE_NAME) != inProperties.end())
            {
                translate.setRaw(inProperties.at(TRANSLATE_ATTRIBUTE_NAME));
            }

            if (inProperties.find(ROTATE_ATTRIBUTE_NAME) != inProperties.end())
            {
                rotate.setRaw(inProperties.at(ROTATE_ATTRIBUTE_NAME));
            }

            if (inProperties.find(SCALE_ATTRIBUTE_NAME) != inProperties.end())
            {
                scale.setRaw(inProperties.at(SCALE_ATTRIBUTE_NAME));
            }

            if (inProperties.find(TRANSFORM_ORIGIN_ATTRIBUTE_NAME) != inProperties.end())
            {
                transformOrigin.setRaw(inProperties.at(TRANSFORM_ORIGIN_ATTRIBUTE_NAME));
            }

            margin.setProperties(
                inProperties,
                Style::MARGIN_ATTRIBUTE_NAME,
                Style::MARGIN_TOP_ATTRIBUTE_NAME,
                Style::MARGIN_BOTTOM_ATTRIBUTE_NAME,
                Style::MARGIN_LEFT_ATTRIBUTE_NAME,
                Style::MARGIN_RIGHT_ATTRIBUTE_NAME
            );

            padding.setProperties(
                inProperties,
                Style::PADDING_ATTRIBUTE_NAME,
                Style::PADDING_TOP_ATTRIBUTE_NAME,
                Style::PADDING_BOTTOM_ATTRIBUTE_NAME,
                Style::PADDING_LEFT_ATTRIBUTE_NAME,
                Style::PADDING_RIGHT_ATTRIBUTE_NAME
            );

            border.setProperties(inProperties);

            gap.setProperties(
                inProperties,
                Style::GAP_ATTRIBUTE_NAME,
                Style::GAP_TOP_ATTRIBUTE_NAME,
                Style::GAP_BOTTOM_ATTRIBUTE_NAME,
                Style::GAP_LEFT_ATTRIBUTE_NAME,
                Style::GAP_RIGHT_ATTRIBUTE_NAME
            );

            radius.setProperties(
                inProperties,
                Style::BORDER_RADIUS_ATTRIBUTE_NAME,
                Style::BORDER_TOP_LEFT_RADIUS_ATTRIBUTE_NAME,
                Style::BORDER_TOP_RIGHT_RADIUS_ATTRIBUTE_NAME,
                Style::BORDER_BOTTOM_RIGHT_RADIUS_ATTRIBUTE_NAME,
                Style::BORDER_BOTTOM_LEFT_RADIUS_ATTRIBUTE_NAME
            );

            if (inProperties.find(OVERFLOW_ATTRIBUTE_NAME) != inProperties.end())
            {
                const std::vector<String> values = splitOneliner(inProperties.at(OVERFLOW_ATTRIBUTE_NAME));

                const bool bValues1 = static_cast<bool>(values.size() == 1);

                if (bValues1)
                {
                    overflowX.setRaw(values.at(0));
                    overflowY.setRaw(values.at(0));
                }

                const bool bValuesAtLeast2 = !bValues1 && (values.size() >= 2);

                if (bValuesAtLeast2)
                {
                    overflowX.setRaw(values.at(0));
                    overflowY.setRaw(values.at(1));
                }
            }

            if (inProperties.find(OVERFLOW_X_ATTRIBUTE_NAME) != inProperties.end())
            {
                overflowX.setRaw(inProperties.at(OVERFLOW_X_ATTRIBUTE_NAME));
            }

            if (inProperties.find(OVERFLOW_Y_ATTRIBUTE_NAME) != inProperties.end())
            {
                overflowY.setRaw(inProperties.at(OVERFLOW_Y_ATTRIBUTE_NAME));
            }

            if (inProperties.find(ESCAPE_ATTRIBUTE_NAME) != inProperties.end())
            {
                escape.setRaw(inProperties.at(ESCAPE_ATTRIBUTE_NAME));
            }

            if (inProperties.find(CURSOR_ATTRIBUTE_NAME) != inProperties.end())
            {
                cursor.setRaw(inProperties.at(CURSOR_ATTRIBUTE_NAME));
            }

            parseTransitions(inProperties);
            parseAnimation(inProperties);

            refresh();
        }

        void Style::copyValuesFrom(const Style& inStyle)
        {
            display.copyValue(inStyle.display);
            zIndex.copyValue(inStyle.zIndex);
            width.copyValue(inStyle.width);
            height.copyValue(inStyle.height);

            flex.direction.copyValue(inStyle.flex.direction);
            flex.wrap.copyValue(inStyle.flex.wrap);

            position.copyValue(inStyle.position);
            align.copyValue(inStyle.align);

            margin.top.copyValue(inStyle.margin.top);
            margin.bottom.copyValue(inStyle.margin.bottom);
            margin.left.copyValue(inStyle.margin.left);
            margin.right.copyValue(inStyle.margin.right);

            padding.top.copyValue(inStyle.padding.top);
            padding.bottom.copyValue(inStyle.padding.bottom);
            padding.left.copyValue(inStyle.padding.left);
            padding.right.copyValue(inStyle.padding.right);

            border.width.top.copyValue(inStyle.border.width.top);
            border.width.bottom.copyValue(inStyle.border.width.bottom);
            border.width.left.copyValue(inStyle.border.width.left);
            border.width.right.copyValue(inStyle.border.width.right);
            border.typeTop.copyValue(inStyle.border.typeTop);
            border.typeBottom.copyValue(inStyle.border.typeBottom);
            border.typeLeft.copyValue(inStyle.border.typeLeft);
            border.typeRight.copyValue(inStyle.border.typeRight);
            border.colorTop.copyValue(inStyle.border.colorTop);
            border.colorBottom.copyValue(inStyle.border.colorBottom);
            border.colorLeft.copyValue(inStyle.border.colorLeft);
            border.colorRight.copyValue(inStyle.border.colorRight);

            gap.top.copyValue(inStyle.gap.top);
            gap.bottom.copyValue(inStyle.gap.bottom);
            gap.left.copyValue(inStyle.gap.left);
            gap.right.copyValue(inStyle.gap.right);

            overflowX.copyValue(inStyle.overflowX);
            overflowY.copyValue(inStyle.overflowY);
            escape.copyValue(inStyle.escape);

            radius.x.top.copyValue(inStyle.radius.x.top);
            radius.x.bottom.copyValue(inStyle.radius.x.bottom);
            radius.x.left.copyValue(inStyle.radius.x.left);
            radius.x.right.copyValue(inStyle.radius.x.right);

            radius.y.top.copyValue(inStyle.radius.y.top);
            radius.y.bottom.copyValue(inStyle.radius.y.bottom);
            radius.y.left.copyValue(inStyle.radius.y.left);
            radius.y.right.copyValue(inStyle.radius.y.right);

            background.color.copyValue(inStyle.background.color);
            background.image.copyValue(inStyle.background.image);

            background.gradients = inStyle.background.gradients;

            foregroundColor.copyValue(inStyle.foregroundColor);
            opacity.copyValue(inStyle.opacity);
            filter.blur.copyValue(inStyle.filter.blur);
            backdrop.blur.copyValue(inStyle.backdrop.blur);
            transform.copyValue(inStyle.transform);
            translate.copyValue(inStyle.translate);
            rotate.copyValue(inStyle.rotate);
            scale.copyValue(inStyle.scale);
            transformOrigin.copyValue(inStyle.transformOrigin);

            font.family.copyValue(inStyle.font.family);
            font.size.copyValue(inStyle.font.size);
            font.weight.copyValue(inStyle.font.weight);
            letterSpacing.copyValue(inStyle.letterSpacing);
            wordBreak.copyValue(inStyle.wordBreak);
            cursor.copyValue(inStyle.cursor);

            transitions = inStyle.transitions;
            animation   = inStyle.animation;

            refreshTransitionLookup();
        }

        void Style::resetValues()
        {
            static const Style defaults;

            copyValuesFrom(defaults);
        }

        void Style::snapshot()
        {
            m_snapshot.mask.reset();

            for (std::size_t i = 0; i < StylePropertyTable::COUNT; i++)
            {
                const StylePropertyId id = static_cast<StylePropertyId>(i);

                if (readAnimated(id, m_snapshot.values.data() + StylePropertyTable::sOffset(id)))
                {
                    m_snapshot.mask.set(i);
                }
            }
        }

        void Style::restore()
        {
            for (std::size_t i = 0; i < StylePropertyTable::COUNT; i++)
            {
                if (!m_snapshot.mask.test(i))
                {
                    continue;
                }

                const StylePropertyId  id         = static_cast<StylePropertyId>(i);
                const StyleTransition* transition = findTransition(id);

                if (!transition || transition->duration <= 0.0f)
                {
                    continue;
                }

                writeAnimated(id, m_snapshot.values.data() + StylePropertyTable::sOffset(id));
            }
        }

        bool Style::isFillPercent(const String& inRaw) const
        {
            const String value = inRaw.trim();

            return value.equals("100%") || value.equals("100.0%");
        }

        bool Style::canKeepFillPercent(SizeDirection inDirection) const
        {
            if (!hasParent())
            {
                return false;
            }

            if (isPosition(StylePosition::Absolute) || position.getRaw().equals(POSITION_TYPE_ABSOLUTE))
            {
                return false;
            }

            const Component* layoutParent = m_snapshot.parent->getParent();

            if (!layoutParent)
            {
                return false;
            }

            const Style& parentStyle = layoutParent->getStyle();

            if (!parentStyle.isDisplay(StyleDisplay::Flex) || parentStyle.flex.wrap.get() != StyleFlexWrap::NoWrap)
            {
                return false;
            }

            const bool bIsRow = parentStyle.flex.direction.get() == StyleFlexDirection::Row;

            return inDirection == SizeDirection::Horizontal ? bIsRow : !bIsRow;
        }

        float Style::preservedFillPercent(float inParsed, float inLaidOut) const
        {
            if (inParsed > 0.01f)
            {
                return inParsed;
            }

            if (inLaidOut > 0.01f)
            {
                return inLaidOut;
            }

            return 0.0f;
        }

        void Style::resolveFillPercent(const Vec2& inRemaining)
        {
            if (isFillPercent(width.value.getRaw()))
            {
                const float next = std::max(0.0f, inRemaining.x);

                if (std::abs(width.value.get() - next) > 0.01f)
                {
                    width.value.set(next);
                }
            }

            if (isFillPercent(height.value.getRaw()))
            {
                const float next = std::max(0.0f, inRemaining.y);

                if (std::abs(height.value.get() - next) > 0.01f)
                {
                    height.value.set(next);
                }
            }
        }

        void Style::clampSize(float& outWidth, float& outHeight) const
        {
            width.clamp(outWidth);
            height.clamp(outHeight);
        }

        const StyleAnimatedValues& Style::getSnapshotValues() const
        {
            return m_snapshot.values;
        }

        const StyleAnimatedMask& Style::getSnapshotMask() const
        {
            return m_snapshot.mask;
        }

        bool Style::readAnimated(StylePropertyId inId, float* outValues) const
        {
            const StylePropertyEntry& entry = StylePropertyTable::sGet(inId);

            if (!entry.read)
            {
                return false;
            }

            return entry.read(*this, outValues);
        }

        void Style::writeAnimated(StylePropertyId inId, const float* inValues)
        {
            const StylePropertyEntry& entry = StylePropertyTable::sGet(inId);

            if (!entry.write)
            {
                return;
            }

            entry.write(*this, inValues);
        }

        void Style::refreshTransitionLookup()
        {
            m_snapshot.transitions.fill(nullptr);

            for (std::size_t i = 0; i < StylePropertyTable::COUNT; i++)
            {
                const String target = StylePropertyTable::sGet(static_cast<StylePropertyId>(i)).name;

                const StyleTransition* all       = nullptr;
                const StyleTransition* shorthand = nullptr;
                const StyleTransition* specific  = nullptr;

                for (const StyleTransition& transition : transitions)
                {
                    if (transition.property.equals(TRANSITION_PROPERTY_ALL))
                    {
                        all = &transition;
                    }

                    const bool bPropertyMatchesTarget = static_cast<bool>(transition.property.equals(target));

                    if (bPropertyMatchesTarget)
                    {
                        specific = &transition;
                    }

                    const bool bSCoversProperty =
                        !bPropertyMatchesTarget && (sCoversProperty(transition.property, target));

                    if (bSCoversProperty)
                    {
                        shorthand = &transition;
                    }
                }

                m_snapshot.transitions.at(i) = specific ? specific : (shorthand ? shorthand : all);
            }
        }

        const StyleTransition* Style::findTransition(StylePropertyId inId) const
        {
            return m_snapshot.transitions.at(static_cast<std::size_t>(inId));
        }

        bool Style::hasParent() const
        {
            return m_snapshot.parent != nullptr;
        }

        void Style::setParent(const Component* inComponent)
        {
            if (m_snapshot.parent == inComponent)
            {
                return;
            }

            m_snapshot.parent = inComponent;

            refresh();
        }

        void Style::refresh()
        {
            refreshDisplay();
            refreshFlex();
            refreshZIndex();
            refreshSize();
            refreshPosition();
            refreshMargin();
            refreshPadding();
            refreshBorder();
            refreshGap();
            refreshOverflow();
            refreshRadius();
            refreshAlignment();
            refreshBackground();
            refreshForegroundColor();
            refreshOpacity();
            refreshFilter();
            refreshTransform();
            refreshFont();
            refreshLetterSpacing();
            refreshWordBreak();
            refreshCursor();
        }

        void Style::refreshDisplay()
        {
            display.refresh();
        }

        void Style::refreshFlex()
        {
            flex.refresh();
        }

        void Style::refreshZIndex()
        {
            zIndex.refresh();
        }

        void Style::refreshSize()
        {
            width.refresh();
            height.refresh();
        }

        void Style::refreshPosition()
        {
            position.refresh();
        }

        void Style::refreshAlignment()
        {
            align.refresh();
        }

        void Style::refreshMargin()
        {
            margin.refresh();
        }

        void Style::refreshPadding()
        {
            padding.refresh();
        }

        void Style::refreshBorder()
        {
            border.refresh();
        }

        void Style::refreshGap()
        {
            gap.refresh();
        }

        void Style::refreshOverflow()
        {
            overflowX.refresh();
            overflowY.refresh();
            escape.refresh();

            if (overflowX.get() == StyleOverflow::Visible && overflowY.get() != StyleOverflow::Visible)
            {
                overflowX.set(StyleOverflow::Auto);
            }

            if (overflowY.get() == StyleOverflow::Visible && overflowX.get() != StyleOverflow::Visible)
            {
                overflowY.set(StyleOverflow::Auto);
            }
        }

        void Style::refreshRadius()
        {
            radius.refresh();

            if (hasParent())
            {
                const Vec2& size = m_snapshot.parent->getSize();

                radius.constrain(size.x, size.y);
            }
        }

        StyleOverflow Style::parseOverflow(const String& inValue) const
        {
            const String value = parseText(inValue);

            if (value.equals(OVERFLOW_TYPE_HIDDEN))
            {
                return StyleOverflow::Hidden;
            }

            if (value.equals(OVERFLOW_TYPE_SCROLL))
            {
                return StyleOverflow::Scroll;
            }

            if (value.equals(OVERFLOW_TYPE_AUTO))
            {
                return StyleOverflow::Auto;
            }

            return StyleOverflow::Visible;
        }

        StyleBorderType Style::parseBorderType(const String& inValue) const
        {
            const String value = parseText(inValue).trim().toLower();

            if (value.equals(BORDER_STYLE_TYPE_SOLID) || value.equals(BORDER_STYLE_TYPE_DASHED) ||
                value.equals(BORDER_STYLE_TYPE_DOTTED) || value.equals(BORDER_STYLE_TYPE_DOUBLE) ||
                value.equals(BORDER_STYLE_TYPE_GROOVE) || value.equals(BORDER_STYLE_TYPE_RIDGE) ||
                value.equals(BORDER_STYLE_TYPE_INSET) || value.equals(BORDER_STYLE_TYPE_OUTSET))
            {
                return StyleBorderType::Solid;
            }

            return StyleBorderType::None;
        }

        void Style::refreshBackground()
        {
            background.refresh();

            const String colorRaw = parseText(background.color.getRaw());
            const String imageRaw = parseText(background.image.getRaw());

            const bool bImageRaw = static_cast<bool>(StyleGradient::sIsDeclaration(imageRaw));

            if (bImageRaw)
            {
                background.gradients = parseGradients(imageRaw);
            }

            const bool bColorRaw = !bImageRaw && (StyleGradient::sIsDeclaration(colorRaw));

            if (bColorRaw)
            {
                background.gradients = parseGradients(colorRaw);
            }

            if (!bImageRaw && !bColorRaw)
            {
                background.gradients = {};
            }
        }

        void Style::refreshForegroundColor()
        {
            foregroundColor.refresh();
        }

        void Style::refreshOpacity()
        {
            opacity.refresh();
        }

        void Style::refreshFilter()
        {
            filter.refresh();
            backdrop.refresh();
        }

        void Style::refreshTransform()
        {
            transform.refresh();
            translate.refresh();
            rotate.refresh();
            scale.refresh();
            transformOrigin.refresh();
        }

        StyleTransform Style::getTransform() const
        {
            StyleTransform result           = transform.get();
            const Vec2     extraTranslation = translate.get();
            const Vec2     extraScale       = scale.get();

            result.translation.x += extraTranslation.x;
            result.translation.y += extraTranslation.y;
            result.rotation += rotate.get();
            result.scale.x *= extraScale.x;
            result.scale.y *= extraScale.y;

            return result;
        }

        Vec2 Style::getTransformOrigin() const
        {
            return getTransformOrigin(hasParent() ? m_snapshot.parent->getBorderSize() : Vec2::sZero());
        }

        Vec2 Style::getTransformOrigin(const Vec2& inBox) const
        {
            if (transformOrigin.getRaw().isEmpty())
            {
                return Vec2(inBox.x * 0.5f, inBox.y * 0.5f);
            }

            return parseTransformOrigin(transformOrigin.getRaw(), inBox);
        }

        float Style::parseFilter(const String& inValue) const
        {
            const String value = parseText(inValue).trim();

            if (value.isEmpty() || value.equals(FILTER_TYPE_NONE))
            {
                return 0.0f;
            }

            float blur = 0.0f;

            for (const String& block : splitOneliner(value))
            {
                const String token = block.trim();

                if (!token.startsWith(FILTER_BLUR_KEYWORD) || !token.contains(METHOD_PARAMS_OPENING))
                {
                    continue;
                }

                const String argument = token.getBetween(METHOD_PARAMS_OPENING, METHOD_PARAMS_CLOSING).trim();

                if (argument.isEmpty() || argument.contains(Size::PERCENTAGE_UNIT))
                {
                    continue;
                }

                const float radius = std::max(0.0f, parseSize(argument, SizeDirection::Horizontal));

                blur = std::sqrt((blur * blur) + (radius * radius));
            }

            return blur;
        }

        StyleTransform Style::parseTransform(const String& inValue) const
        {
            StyleTransform result;
            const String   value = parseText(inValue).trim();

            if (value.isEmpty() || value.equals(TRANSFORM_TYPE_NONE))
            {
                return result;
            }

            Vec2 selfBox = hasParent() ? m_snapshot.parent->getBorderSize() : Vec2::sZero();

            for (const String& block : splitOneliner(value))
            {
                const String token = block.trim();

                if (!token.contains(METHOD_PARAMS_OPENING))
                {
                    continue;
                }

                const String argument          = token.getBetween(METHOD_PARAMS_OPENING, METHOD_PARAMS_CLOSING).trim();
                const std::vector<String> args = argument.split(METHOD_PARAMS_SEPARATOR);

                if (token.startsWith(TRANSFORM_TRANSLATE_X_KEYWORD))
                {
                    if (!args.empty())
                    {
                        result.translation.x += parseSize(args.at(0).trim(), SizeDirection::Horizontal, &selfBox);
                    }

                    continue;
                }

                if (token.startsWith(TRANSFORM_TRANSLATE_Y_KEYWORD))
                {
                    if (!args.empty())
                    {
                        result.translation.y += parseSize(args.at(0).trim(), SizeDirection::Vertical, &selfBox);
                    }

                    continue;
                }

                if (token.startsWith(TRANSFORM_TRANSLATE_KEYWORD))
                {
                    const Vec2 translation = parseTranslation(argument);

                    result.translation.x += translation.x;
                    result.translation.y += translation.y;

                    continue;
                }

                if (token.startsWith(TRANSFORM_ROTATE_KEYWORD))
                {
                    result.rotation += parseRotation(argument);

                    continue;
                }

                if (token.startsWith(TRANSFORM_SCALE_X_KEYWORD))
                {
                    if (!args.empty())
                    {
                        result.scale.x *= parseScale(args.at(0).trim()).x;
                    }

                    continue;
                }

                if (token.startsWith(TRANSFORM_SCALE_Y_KEYWORD))
                {
                    if (!args.empty())
                    {
                        result.scale.y *= parseScale(args.at(0).trim()).y;
                    }

                    continue;
                }

                if (token.startsWith(TRANSFORM_SCALE_KEYWORD))
                {
                    const Vec2 scaleValue = parseScale(argument);

                    result.scale.x *= scaleValue.x;
                    result.scale.y *= scaleValue.y;
                }
            }

            return result;
        }

        Vec2 Style::parseTranslation(const String& inValue) const
        {
            const String value = parseText(inValue).trim();

            if (value.isEmpty() || value.equals(TRANSFORM_TYPE_NONE))
            {
                return Vec2::sZero();
            }

            std::vector<String> tokens = value.split(METHOD_PARAMS_SEPARATOR);

            if (tokens.size() < 2)
            {
                tokens = splitOneliner(value);
            }

            if (tokens.empty())
            {
                return Vec2::sZero();
            }

            Vec2 selfBox = hasParent() ? m_snapshot.parent->getBorderSize() : Vec2::sZero();

            const float x = parseSize(tokens.at(0).trim(), SizeDirection::Horizontal, &selfBox);
            const float y =
                tokens.size() > 1 ? parseSize(tokens.at(1).trim(), SizeDirection::Vertical, &selfBox) : 0.0f;

            return {x, y};
        }

        float Style::parseRotation(const String& inValue) const
        {
            const String value = parseText(inValue).trim();

            if (value.isEmpty() || value.equals(TRANSFORM_TYPE_NONE))
            {
                return 0.0f;
            }

            if (value.endsWith(TRANSFORM_DEGREE_UNIT))
            {
                return parseSize(value.substr(0, value.size() - 3), SizeDirection::Horizontal);
            }

            if (value.endsWith(TRANSFORM_RADIAN_UNIT))
            {
                return parseSize(value.substr(0, value.size() - 3), SizeDirection::Horizontal) * Math::RAD_TO_DEG;
            }

            if (value.endsWith(TRANSFORM_TURN_UNIT))
            {
                return parseSize(value.substr(0, value.size() - 4), SizeDirection::Horizontal) * 360.0f;
            }

            return parseSize(value, SizeDirection::Horizontal);
        }

        Vec2 Style::parseScale(const String& inValue) const
        {
            const String value = parseText(inValue).trim();

            if (value.isEmpty() || value.equals(TRANSFORM_TYPE_NONE))
            {
                return Vec2::sOne();
            }

            auto parseFactor = [this](const String& inFactor, SizeDirection inDirection) -> float
            {
                const String factor = inFactor.trim();

                if (factor.endsWith(Size::PERCENTAGE_UNIT))
                {
                    return parseSize(factor.substr(0, factor.size() - 1), inDirection) / 100.0f;
                }

                return parseSize(factor, inDirection);
            };

            const std::vector<String> args = value.split(METHOD_PARAMS_SEPARATOR);

            if (args.size() >= 2)
            {
                return {
                    parseFactor(args.at(0), SizeDirection::Horizontal),
                    parseFactor(args.at(1), SizeDirection::Vertical)
                };
            }

            const std::vector<String> tokens = splitOneliner(value);

            if (tokens.size() >= 2)
            {
                return {
                    parseFactor(tokens.at(0), SizeDirection::Horizontal),
                    parseFactor(tokens.at(1), SizeDirection::Vertical)
                };
            }

            if (!args.empty() && !args.at(0).trim().isEmpty())
            {
                const float factor = parseFactor(args.at(0), SizeDirection::Horizontal);

                return {factor, factor};
            }

            if (!tokens.empty())
            {
                const float factor = parseFactor(tokens.at(0), SizeDirection::Horizontal);

                return {factor, factor};
            }

            return Vec2::sOne();
        }

        Vec2 Style::parseTransformOrigin(const String& inValue) const
        {
            return parseTransformOrigin(inValue, hasParent() ? m_snapshot.parent->getBorderSize() : Vec2::sZero());
        }

        Vec2 Style::parseTransformOrigin(const String& inValue, const Vec2& inBox) const
        {
            const String value  = parseText(inValue).trim();
            const Vec2   center = inBox * 0.5f;

            if (value.isEmpty())
            {
                return center;
            }

            std::vector<String> tokens;

            for (const String& block : splitOneliner(value))
            {
                const String token = block.trim();

                if (!token.isEmpty())
                {
                    tokens.push_back(token);
                }
            }

            if (tokens.empty())
            {
                return center;
            }

            auto isLeft   = [](const String& inToken) { return inToken.equals(TRANSFORM_ORIGIN_TYPE_LEFT); };
            auto isRight  = [](const String& inToken) { return inToken.equals(TRANSFORM_ORIGIN_TYPE_RIGHT); };
            auto isTop    = [](const String& inToken) { return inToken.equals(TRANSFORM_ORIGIN_TYPE_TOP); };
            auto isBottom = [](const String& inToken) { return inToken.equals(TRANSFORM_ORIGIN_TYPE_BOTTOM); };
            auto isCenter = [](const String& inToken) { return inToken.equals(TRANSFORM_ORIGIN_TYPE_CENTER); };

            auto parseAxis = [&](const String& inToken, SizeDirection inDirection) -> float
            {
                if (isLeft(inToken) || isTop(inToken))
                {
                    return 0.0f;
                }

                if (isCenter(inToken))
                {
                    return inDirection == SizeDirection::Horizontal ? center.x : center.y;
                }

                if (isRight(inToken))
                {
                    return inBox.x;
                }

                if (isBottom(inToken))
                {
                    return inBox.y;
                }

                return parseSize(inToken, inDirection, &inBox);
            };

            if (tokens.size() == 1)
            {
                const String& token = tokens.at(0);

                if (isTop(token) || isBottom(token))
                {
                    return {center.x, parseAxis(token, SizeDirection::Vertical)};
                }

                return {parseAxis(token, SizeDirection::Horizontal), center.y};
            }

            String xToken = tokens.at(0);
            String yToken = tokens.at(1);

            const bool bIsFirstTopBottom  = isTop(xToken) || isBottom(xToken);
            const bool bIsSecondTopBottom = isTop(yToken) || isBottom(yToken);
            const bool bIsFirstLeftRight  = isLeft(xToken) || isRight(xToken);
            const bool bIsSecondLeftRight = isLeft(yToken) || isRight(yToken);

            if ((bIsFirstTopBottom && !bIsSecondTopBottom) ||
                (bIsSecondLeftRight && !bIsFirstLeftRight && !bIsFirstTopBottom))
            {
                std::swap(xToken, yToken);
            }

            return {parseAxis(xToken, SizeDirection::Horizontal), parseAxis(yToken, SizeDirection::Vertical)};
        }

        void Style::refreshFont()
        {
            font.refresh();
        }

        void Style::refreshLetterSpacing()
        {
            letterSpacing.refresh();
        }

        void Style::refreshWordBreak()
        {
            if (wordBreak.getRaw().isEmpty())
            {
                wordBreak.set(hasParent() ? m_snapshot.parent->getStyle().wordBreak.get() : StyleWordBreak::Normal);

                return;
            }

            wordBreak.refresh();
        }

        void Style::refreshCursor()
        {
            if (cursor.getRaw().isEmpty())
            {
                cursor.set(hasParent() ? m_snapshot.parent->getStyle().cursor.get() : WindowCursor::Default);

                return;
            }

            cursor.refresh();
        }

        WindowCursor Style::parseCursor(const String& inValue) const
        {
            const String value = parseText(inValue).trim().toLower();

            if (value.equals(CURSOR_TYPE_POINTER))
            {
                return WindowCursor::Pointer;
            }

            if (value.equals(CURSOR_TYPE_TEXT))
            {
                return WindowCursor::Text;
            }

            if (value.equals(CURSOR_TYPE_CROSSHAIR))
            {
                return WindowCursor::Crosshair;
            }

            if (value.equals(CURSOR_TYPE_MOVE))
            {
                return WindowCursor::Move;
            }

            if (value.equals(CURSOR_TYPE_NOT_ALLOWED))
            {
                return WindowCursor::NotAllowed;
            }

            if (value.equals(CURSOR_TYPE_WAIT))
            {
                return WindowCursor::Wait;
            }

            if (value.equals(CURSOR_TYPE_PROGRESS))
            {
                return WindowCursor::Progress;
            }

            if (value.equals(CURSOR_TYPE_GRAB))
            {
                return WindowCursor::Grab;
            }

            if (value.equals(CURSOR_TYPE_GRABBING))
            {
                return WindowCursor::Grabbing;
            }

            if (value.equals(CURSOR_TYPE_NS_RESIZE))
            {
                return WindowCursor::NsResize;
            }

            if (value.equals(CURSOR_TYPE_EW_RESIZE))
            {
                return WindowCursor::EwResize;
            }

            if (value.equals(CURSOR_TYPE_NESW_RESIZE))
            {
                return WindowCursor::NeswResize;
            }

            if (value.equals(CURSOR_TYPE_NWSE_RESIZE))
            {
                return WindowCursor::NwseResize;
            }

            if (value.equals(CURSOR_TYPE_NONE))
            {
                return WindowCursor::None;
            }

            return WindowCursor::Default;
        }

        Color::Rgba Style::parseColor(const String& inValue) const
        {
            String result = "";

            const bool bValueStartsRgbOrValueStartsRgba =
                static_cast<bool>(inValue.startsWith(RGB_KEYWORD) || inValue.startsWith(RGBA_KEYWORD));

            if (bValueStartsRgbOrValueStartsRgba)
            {
                const String keyword = inValue.startsWith(RGBA_KEYWORD) ? RGBA_KEYWORD : RGB_KEYWORD;

                const std::vector<String> params =
                    inValue.getBetween(METHOD_PARAMS_OPENING, METHOD_PARAMS_CLOSING).split(METHOD_PARAMS_SEPARATOR);

                if (params.empty())
                {
                    throw std::runtime_error("Invalid " + keyword + " parameters");
                }

                result.append(keyword);
                result.append(METHOD_PARAMS_OPENING);

                for (const String& param : params)
                {
                    result.append(parseText(param.trim()));
                    result.append(",");
                }

                result.popBack();
                result.append(METHOD_PARAMS_CLOSING);
            }

            if (!bValueStartsRgbOrValueStartsRgba)
            {
                result = parseText(inValue);
            }

            return Color::toRgba(result);
        }

        StyleGradient::List Style::parseGradients(const String& inValue) const
        {
            return StyleGradient::sParseList(
                parseText(inValue),
                [this](const String& inColor) { return parseColor(inColor); }
            );
        }

        static Vec2 percentContainingSize(const Component* inBox, const Component* inChild)
        {
            if (!inBox)
            {
                return Vec2::sZero();
            }

            Vec2 size = inBox->getInnerLayoutSize();

            const Style& style = inBox->getStyle();

            if (!style.isDisplay(StyleDisplay::Flex) || style.flex.wrap.get() == StyleFlexWrap::Wrap)
            {
                return size;
            }

            if (inChild)
            {
                const Style& childStyle = inChild->getStyle();
                const bool   bIsRow     = style.flex.direction.get() == StyleFlexDirection::Row;
                const bool   bIsFill    = bIsRow ? childStyle.isFillPercent(childStyle.width.value.getRaw())
                                                 : childStyle.isFillPercent(childStyle.height.value.getRaw());

                if (bIsFill)
                {
                    return inBox->getRemainingContentSize(inChild);
                }
            }

            std::uint32_t count = 0;

            for (const Component* child : inBox->getChildren())
            {
                if (!child || !child->isDisplayable() || child->getStyle().isPosition(StylePosition::Absolute))
                {
                    continue;
                }

                count++;
            }

            if (count < 2)
            {
                return size;
            }

            const float gaps          = static_cast<float>(count - 1);
            const bool  bDirectionRow = static_cast<bool>(style.flex.direction.get() == StyleFlexDirection::Row);

            if (bDirectionRow)
            {
                size.x = std::max(0.0f, size.x - gaps * style.gap.left.get());
            }

            if (!bDirectionRow)
            {
                size.y = std::max(0.0f, size.y - gaps * style.gap.top.get());
            }

            return size;
        }

        float Style::parseSize(const String& inValue, SizeDirection inDirection, const Vec2* inBox) const
        {
            Size result;

            result.setFontSize(Box::Font::BASE_SIZE);
            result.setTextParser([this](const String& inValue) { return parseText(inValue); });

            if (hasParent())
            {
                const Component* sizeRoot = nullptr;

                for (const Component* node = m_snapshot.parent; node; node = node->getParent())
                {
                    if (dynamic_cast<const Viewport*>(node))
                    {
                        sizeRoot = node;

                        break;
                    }
                }

                if (!sizeRoot && m_snapshot.parent->hasRoot())
                {
                    sizeRoot = m_snapshot.parent->getRoot();
                }

                if (sizeRoot)
                {
                    result.setRoot(sizeRoot->getSize());
                }
            }

            const bool bHasBox = static_cast<bool>(inBox);

            if (bHasBox)
            {
                result.setParent(*inBox);
            }

            const bool bHasParent = !bHasBox && (hasParent());

            if (bHasParent)
            {
                const Component* containingBlock = m_snapshot.parent->getContainingBlock();

                if (containingBlock && containingBlock != m_snapshot.parent)
                {
                    const bool bIsAbsolute = m_snapshot.parent->getStyle().isPosition(StylePosition::Absolute);

                    result.setParent(
                        bIsAbsolute ? containingBlock->getInnerLayoutSize()
                                    : percentContainingSize(containingBlock, m_snapshot.parent)
                    );
                }
            }

            return result.parse(inValue, inDirection);
        }

        float Style::parseSizeLimit(const String& inValue, SizeDirection inDirection) const
        {
            const String value = parseText(inValue).trim().toLower();

            if (value.isEmpty() || value.equals(SIZE_LIMIT_TYPE_NONE) || value.equals(Size::AUTO_KEYWORD))
            {
                return 0.0f;
            }

            return std::max(0.0f, parseSize(inValue, inDirection));
        }

        float Style::parseWeight(const String& inValue) const
        {
            const String value = parseText(inValue).trim().toLower();

            if (value.isEmpty() || value.equals(FONT_WEIGHT_TYPE_NORMAL))
            {
                return FONT_WEIGHT_NORMAL_VALUE;
            }

            if (value.equals(FONT_WEIGHT_TYPE_BOLD))
            {
                return FONT_WEIGHT_BOLD_VALUE;
            }

            const float inherited =
                hasParent() ? m_snapshot.parent->getStyle().font.weight.get() : FONT_WEIGHT_NORMAL_VALUE;

            if (value.equals(FONT_WEIGHT_TYPE_BOLDER))
            {
                if (inherited <= 300.0f)
                {
                    return FONT_WEIGHT_NORMAL_VALUE;
                }

                if (inherited <= 500.0f)
                {
                    return FONT_WEIGHT_BOLD_VALUE;
                }

                return 900.0f;
            }

            if (value.equals(FONT_WEIGHT_TYPE_LIGHTER))
            {
                if (inherited <= FONT_WEIGHT_NORMAL_VALUE)
                {
                    return 100.0f;
                }

                if (inherited <= FONT_WEIGHT_BOLD_VALUE)
                {
                    return FONT_WEIGHT_NORMAL_VALUE;
                }

                return FONT_WEIGHT_BOLD_VALUE;
            }

            if (value.isNaN())
            {
                return FONT_WEIGHT_NORMAL_VALUE;
            }

            try
            {
                return std::clamp(std::stof(value.toStandard()), 1.0f, 1000.0f);
            }
            catch (const std::exception&)
            {
                return FONT_WEIGHT_NORMAL_VALUE;
            }
        }

        String Style::parseReference(const String& inValue) const
        {
            const std::size_t open = inValue.firstOf(METHOD_PARAMS_OPENING);

            if (open == String::npos)
            {
                return inValue;
            }

            std::uint32_t depth = 0;
            std::size_t   close = String::npos;

            for (std::size_t i = open; i < inValue.size(); i++)
            {
                const char character = inValue.at(i);

                if (character == METHOD_PARAMS_OPENING)
                {
                    depth++;

                    continue;
                }

                if (character != METHOD_PARAMS_CLOSING)
                {
                    continue;
                }

                depth--;

                if (depth == 0)
                {
                    close = i;

                    break;
                }
            }

            if (close == String::npos)
            {
                return inValue;
            }

            String result = "";

            result.append(REFERENCE_VALUE_OPENING);
            result.append(inValue.substr(open + 1, close - open - 1));
            result.append(REFERENCE_VALUE_CLOSING);
            result.append(inValue.substr(close + 1));

            return result;
        }

        String Style::parseText(const String& inValue) const
        {
            if (!hasParent())
            {
                return inValue;
            }

            String value = inValue.trim();

            String expanded;

            for (std::size_t i = 0; i < value.size();)
            {
                if (value.at(i) != VARIABLE_KEYWORD)
                {
                    expanded.append(value.at(i));

                    i++;

                    continue;
                }

                std::size_t end = i + 1;
                while (end < value.size())
                {
                    const char character = value.at(end);

                    if (!std::isalnum(static_cast<unsigned char>(character)) && character != '_' && character != '-')
                    {
                        break;
                    }

                    end++;
                }

                if (end == i + 1)
                {
                    expanded.append(VARIABLE_KEYWORD);

                    i++;

                    continue;
                }

                const String resolved = m_snapshot.parent->getStyleVariable(value.substr(i + 1, end - i - 1));

                if (resolved.isEmpty())
                {
                    expanded.append(value.substr(i, end - i));

                    i = end;

                    continue;
                }

                expanded.append(parseText(resolved));

                i = end;
            }

            value = expanded.trim();

            String previous;
            do
            {
                previous = value;

                const std::size_t ref = value.find("ref(");

                if (ref == String::npos)
                {
                    break;
                }

                String converted;

                converted.append(value.substr(0, ref));
                converted.append(parseReference(value.substr(ref)));

                if (converted.equals(previous))
                {
                    break;
                }

                value = converted;
            } while (!value.equals(previous));

            return m_snapshot.parent->parseText(value);
        }

        void Style::parseTransitions(const StyleRuleset::Properties& inProperties)
        {
            const bool bHasShorthand = inProperties.find(TRANSITION_ATTRIBUTE_NAME) != inProperties.end();
            const bool bHasProperty  = inProperties.find(TRANSITION_PROPERTY_ATTRIBUTE_NAME) != inProperties.end();
            const bool bHasDuration  = inProperties.find(TRANSITION_DURATION_ATTRIBUTE_NAME) != inProperties.end();
            const bool bHasEasing = inProperties.find(TRANSITION_TIMING_FUNCTION_ATTRIBUTE_NAME) != inProperties.end();
            const bool bHasDelay  = inProperties.find(TRANSITION_DELAY_ATTRIBUTE_NAME) != inProperties.end();

            if (!bHasShorthand && !bHasProperty && !bHasDuration && !bHasEasing && !bHasDelay)
            {
                return;
            }

            transitions.clear();

            if (bHasShorthand)
            {
                for (const String& item : splitStyleList(inProperties.at(TRANSITION_ATTRIBUTE_NAME)))
                {
                    StyleTransition transition;
                    bool            bHasDurationToken = false;

                    for (const String& token : splitOneliner(item))
                    {
                        if (isTime(token))
                        {
                            if (!bHasDurationToken)
                            {
                                transition.duration = parseTime(token);
                                bHasDurationToken   = true;

                                continue;
                            }

                            transition.delay = parseTime(token);

                            continue;
                        }

                        if (isEasing(token))
                        {
                            transition.easing = parseEasing(token);

                            continue;
                        }

                        transition.property = token.trim();
                    }

                    if (!transition.property.isEmpty())
                    {
                        transitions.push_back(transition);
                    }
                }
            }

            auto applyList = [&](const String& inKey, auto&& inSetter)
            {
                if (inProperties.find(inKey) == inProperties.end())
                {
                    return;
                }

                const std::vector<String> values = splitStyleList(inProperties.at(inKey));

                if (values.empty())
                {
                    return;
                }

                if (transitions.empty())
                {
                    transitions.push_back(StyleTransition());
                }

                for (std::size_t i = 0; i < transitions.size(); i++)
                {
                    inSetter(transitions.at(i), values.at(std::min(i, values.size() - 1)));
                }
            };

            applyList(
                TRANSITION_PROPERTY_ATTRIBUTE_NAME,
                [](StyleTransition& outTransition, const String& inValue) { outTransition.property = inValue.trim(); }
            );

            applyList(
                TRANSITION_DURATION_ATTRIBUTE_NAME,
                [](StyleTransition& outTransition, const String& inValue)
                { outTransition.duration = parseTime(inValue); }
            );

            applyList(
                TRANSITION_TIMING_FUNCTION_ATTRIBUTE_NAME,
                [](StyleTransition& outTransition, const String& inValue)
                { outTransition.easing = parseEasing(inValue); }
            );

            applyList(
                TRANSITION_DELAY_ATTRIBUTE_NAME,
                [](StyleTransition& outTransition, const String& inValue) { outTransition.delay = parseTime(inValue); }
            );

            refreshTransitionLookup();
        }

        void Style::parseAnimation(const StyleRuleset::Properties& inProperties)
        {
            const bool bHasShorthand = inProperties.find(ANIMATION_ATTRIBUTE_NAME) != inProperties.end();
            const bool bHasName      = inProperties.find(ANIMATION_NAME_ATTRIBUTE_NAME) != inProperties.end();
            const bool bHasDuration  = inProperties.find(ANIMATION_DURATION_ATTRIBUTE_NAME) != inProperties.end();
            const bool bHasEasing = inProperties.find(ANIMATION_TIMING_FUNCTION_ATTRIBUTE_NAME) != inProperties.end();
            const bool bHasDelay  = inProperties.find(ANIMATION_DELAY_ATTRIBUTE_NAME) != inProperties.end();
            const bool bHasIterations =
                inProperties.find(ANIMATION_ITERATION_COUNT_ATTRIBUTE_NAME) != inProperties.end();

            const bool bHasDirection = inProperties.find(ANIMATION_DIRECTION_ATTRIBUTE_NAME) != inProperties.end();
            const bool bHasFill      = inProperties.find(ANIMATION_FILL_MODE_ATTRIBUTE_NAME) != inProperties.end();
            const bool bHasPlayState = inProperties.find(ANIMATION_PLAY_STATE_ATTRIBUTE_NAME) != inProperties.end();

            if (!bHasShorthand && !bHasName && !bHasDuration && !bHasEasing && !bHasDelay && !bHasIterations &&
                !bHasDirection && !bHasFill && !bHasPlayState)
            {
                return;
            }

            auto setAnimationFlag = [&](StyleAnimationFlags inFlag, bool bInIsEnabled)
            {
                if (bInIsEnabled)
                {
                    animation.flags |= inFlag;

                    return;
                }

                animation.flags &= ~inFlag;
            };

            auto parseDirection = [&](const String& inValue)
            {
                const String value = inValue.trim().toLower();

                setAnimationFlag(
                    StyleAnimationFlags::Reverse,
                    value.equals(ANIMATION_DIRECTION_TYPE_REVERSE, ANIMATION_DIRECTION_TYPE_ALTERNATE_REVERSE)
                );
                setAnimationFlag(
                    StyleAnimationFlags::Alternate,
                    value.equals(ANIMATION_DIRECTION_TYPE_ALTERNATE, ANIMATION_DIRECTION_TYPE_ALTERNATE_REVERSE)
                );
            };

            auto parseFill = [&](const String& inValue)
            {
                const String value = inValue.trim().toLower();

                setAnimationFlag(
                    StyleAnimationFlags::FillForwards,
                    value.equals(ANIMATION_FILL_TYPE_FORWARDS, ANIMATION_FILL_TYPE_BOTH)
                );
                setAnimationFlag(
                    StyleAnimationFlags::FillBackwards,
                    value.equals(ANIMATION_FILL_TYPE_BACKWARDS, ANIMATION_FILL_TYPE_BOTH)
                );
            };

            auto parseIterations = [&](const String& inValue)
            {
                const String value = inValue.trim().toLower();

                if (value.equals(ANIMATION_ITERATION_INFINITE))
                {
                    animation.iterations = -1;

                    return;
                }

                if (value.isEmpty() || value.isNaN())
                {
                    animation.iterations = 1;

                    return;
                }

                animation.iterations = static_cast<int>(std::strtod(value.toChar(), nullptr));
            };

            if (bHasShorthand)
            {
                const std::vector<String> items = splitStyleList(inProperties.at(ANIMATION_ATTRIBUTE_NAME));

                if (!items.empty())
                {
                    bool bHasDurationToken = false;

                    for (const String& raw : splitOneliner(items.at(0)))
                    {
                        const String token = parseText(raw);

                        if (isTime(token))
                        {
                            if (!bHasDurationToken)
                            {
                                animation.duration = parseTime(token);
                                bHasDurationToken  = true;

                                continue;
                            }

                            animation.delay = parseTime(token);

                            continue;
                        }

                        if (isEasing(token))
                        {
                            animation.easing = parseEasing(token);

                            continue;
                        }

                        const String value = token.trim().toLower();

                        if (value.equals(ANIMATION_ITERATION_INFINITE) || (!value.isEmpty() && !value.isNaN()))
                        {
                            parseIterations(value);

                            continue;
                        }

                        if (value.equals(
                                ANIMATION_DIRECTION_TYPE_NORMAL,
                                ANIMATION_DIRECTION_TYPE_REVERSE,
                                ANIMATION_DIRECTION_TYPE_ALTERNATE,
                                ANIMATION_DIRECTION_TYPE_ALTERNATE_REVERSE
                            ))
                        {
                            parseDirection(value);

                            continue;
                        }

                        if (value.equals(
                                ANIMATION_FILL_TYPE_NONE,
                                ANIMATION_FILL_TYPE_FORWARDS,
                                ANIMATION_FILL_TYPE_BACKWARDS,
                                ANIMATION_FILL_TYPE_BOTH
                            ))
                        {
                            parseFill(value);

                            continue;
                        }

                        if (value.equals(ANIMATION_PLAY_STATE_TYPE_RUNNING, ANIMATION_PLAY_STATE_TYPE_PAUSED))
                        {
                            setAnimationFlag(
                                StyleAnimationFlags::Paused,
                                value.equals(ANIMATION_PLAY_STATE_TYPE_PAUSED)
                            );

                            continue;
                        }

                        if (value.equals(ANIMATION_NAME_NONE))
                        {
                            animation.name = "";

                            continue;
                        }

                        animation.name = token.trim();
                    }
                }
            }

            if (bHasName)
            {
                const String name = parseText(inProperties.at(ANIMATION_NAME_ATTRIBUTE_NAME)).trim();

                animation.name = name.equals(ANIMATION_NAME_NONE) ? "" : name;
            }

            if (bHasDuration)
            {
                animation.duration = parseTime(parseText(inProperties.at(ANIMATION_DURATION_ATTRIBUTE_NAME)));
            }

            if (bHasEasing)
            {
                animation.easing = parseEasing(inProperties.at(ANIMATION_TIMING_FUNCTION_ATTRIBUTE_NAME));
            }

            if (bHasDelay)
            {
                animation.delay = parseTime(parseText(inProperties.at(ANIMATION_DELAY_ATTRIBUTE_NAME)));
            }

            if (bHasIterations)
            {
                parseIterations(inProperties.at(ANIMATION_ITERATION_COUNT_ATTRIBUTE_NAME));
            }

            if (bHasDirection)
            {
                parseDirection(inProperties.at(ANIMATION_DIRECTION_ATTRIBUTE_NAME));
            }

            if (bHasFill)
            {
                parseFill(inProperties.at(ANIMATION_FILL_MODE_ATTRIBUTE_NAME));
            }

            if (bHasPlayState)
            {
                setAnimationFlag(
                    StyleAnimationFlags::Paused,
                    inProperties.at(ANIMATION_PLAY_STATE_ATTRIBUTE_NAME)
                        .trim()
                        .toLower()
                        .equals(ANIMATION_PLAY_STATE_TYPE_PAUSED)
                );
            }
        }

        static bool consumeBindingOpen(const String& inValue, std::size_t& ioIndex)
        {
            if (ioIndex + 1 >= inValue.size() || inValue.at(ioIndex) != Style::RULESET_OPENING ||
                inValue.at(ioIndex + 1) != Style::RULESET_OPENING)
            {
                return false;
            }

            ioIndex++;

            return true;
        }

        static bool consumeBindingClose(const String& inValue, std::size_t& ioIndex)
        {
            if (ioIndex + 1 >= inValue.size() || inValue.at(ioIndex) != Style::RULESET_CLOSING ||
                inValue.at(ioIndex + 1) != Style::RULESET_CLOSING)
            {
                return false;
            }

            ioIndex++;

            return true;
        }

        static bool updateDeclarationDepth(
            const String& inValue, std::size_t& ioIndex, std::uint32_t& outParenthesis, std::uint32_t& outBinding
        )
        {
            const char character = inValue.at(ioIndex);

            if (consumeBindingOpen(inValue, ioIndex))
            {
                outBinding++;

                return true;
            }

            if (outBinding > 0 && consumeBindingClose(inValue, ioIndex))
            {
                outBinding--;

                return true;
            }

            if (character == METHOD_PARAMS_OPENING)
            {
                outParenthesis++;

                return true;
            }

            if (character == METHOD_PARAMS_CLOSING && outParenthesis > 0)
            {
                outParenthesis--;

                return true;
            }

            return false;
        }

        StyleRuleset::Properties parseDeclarations(const String& inValue)
        {
            StyleRuleset::Properties properties;

            if (inValue.isEmpty())
            {
                return properties;
            }

            const auto flush = [&](const String& inDeclaration)
            {
                const String declaration = inDeclaration.trim();

                if (declaration.isEmpty())
                {
                    return;
                }

                std::size_t   colon            = String::npos;
                std::uint32_t parenthesisCount = 0;
                std::uint32_t bindingCount     = 0;

                for (std::size_t i = 0; i < declaration.size(); i++)
                {
                    if (updateDeclarationDepth(declaration, i, parenthesisCount, bindingCount))
                    {
                        continue;
                    }

                    if (declaration.at(i) != Style::COMMAND_SPERATOR || parenthesisCount > 0 || bindingCount > 0)
                    {
                        continue;
                    }

                    colon = i;

                    break;
                }

                if (colon == String::npos)
                {
                    return;
                }

                const String key   = declaration.substr(0, colon).trim();
                const String value = declaration.substr(colon + 1).trim();

                if (key.isEmpty() || value.isEmpty())
                {
                    return;
                }

                properties[key] = value;
            };

            std::size_t   start            = 0;
            std::uint32_t parenthesisCount = 0;
            std::uint32_t bindingCount     = 0;

            for (std::size_t i = 0; i < inValue.size(); i++)
            {
                if (updateDeclarationDepth(inValue, i, parenthesisCount, bindingCount))
                {
                    continue;
                }

                if (inValue.at(i) != Style::COMMAND_ENDING || parenthesisCount > 0 || bindingCount > 0)
                {
                    continue;
                }

                flush(inValue.substr(start, i - start));

                start = i + 1;
            }

            flush(inValue.substr(start));

            return properties;
        }

        std::vector<String> splitOneliner(const String& inValue)
        {
            std::vector<String> result;

            std::uint32_t start = 0;
            std::uint32_t end   = 0;

            std::uint32_t parenthesisCount = 0;
            std::uint32_t bindingCount     = 0;

            for (std::uint32_t i = 0; i < inValue.size(); i++)
            {
                std::size_t index = i;

                end++;

                if (updateDeclarationDepth(inValue, index, parenthesisCount, bindingCount))
                {
                    if (index > i)
                    {
                        end += static_cast<std::uint32_t>(index - i);
                        i = static_cast<std::uint32_t>(index);
                    }

                    continue;
                }

                if (inValue.at(i) != Style::ONELINE_SEPARATOR || parenthesisCount > 0 || bindingCount > 0)
                {
                    continue;
                }

                const String block = inValue.substr(start, end - start);

                start = end;

                if (block.isEmpty())
                {
                    continue;
                }

                result.push_back(block.trim());
            }

            result.push_back(inValue.substr(start, end - start));

            return result;
        }
    }
}
