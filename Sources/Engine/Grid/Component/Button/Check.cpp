#include "Chicane/Grid/Component/Button/Check.reflected.hpp"

#include "Chicane/Core/Input/Keyboard/Button.hpp"
#include "Chicane/Core/Input/Keyboard/Event.hpp"

namespace Chicane
{
    namespace Grid
    {
        ButtonCheck::ButtonCheck(const XmlNode& inNode)
            : Container(inNode),
              bIsChecked(false),
              checkState(STATE_IDLE),
              m_flags(InputFlags::None)
        {
            load(
                "Assets/Engine/UI/Components/Button/Check/Index.grid",
                "Assets/Engine/UI/Components/Button/Check/Index.decal"
            );

            setAttribute(FOCUSABLE_ATTRIBUTE_NAME, "true");
        }

        bool ButtonCheck::onEvent(const WindowEvent& inEvent)
        {
            if (!isFocused() || inEvent.type != WindowEventType::KeyDown || !inEvent.data)
            {
                return false;
            }

            const Input::KeyboardEvent event = *static_cast<Input::KeyboardEvent*>(inEvent.data);
            if (event.button != Input::KeyboardButton::Space && event.button != Input::KeyboardButton::Return)
            {
                return false;
            }

            toggle();

            return true;
        }

        void ButtonCheck::onTick(float inDeltaTime)
        {
            Container::onTick(inDeltaTime);

            refreshChecked();
        }

        void ButtonCheck::onClick()
        {
            toggle();
        }

        void ButtonCheck::toggle()
        {
            setChecked(!bIsChecked);
        }

        void ButtonCheck::check()
        {
            setChecked(true);
        }

        void ButtonCheck::uncheck()
        {
            setChecked(false);
        }

        void ButtonCheck::setChecked(bool bInIsChecked)
        {
            if (bIsChecked == bInIsChecked)
            {
                refreshState();

                return;
            }

            bIsChecked = bInIsChecked;
            m_flags |= InputFlags::Edited;
            refreshState();
            commit();
            emitInput();
        }

        void ButtonCheck::refreshChecked()
        {
            const String raw = getAttribute(CHECKED_ATTRIBUTE_NAME);
            if (raw.isEmpty())
            {
                refreshState();

                return;
            }

            if (!isReference(raw) && has(m_flags, InputFlags::Edited))
            {
                refreshState();

                return;
            }

            bIsChecked = parseChecked(raw, bIsChecked);
            refreshState();
        }

        void ButtonCheck::refreshState()
        {
            checkState = bIsChecked ? STATE_CHECKED : STATE_IDLE;
        }

        void ButtonCheck::commit()
        {
            const String raw = getAttribute(CHECKED_ATTRIBUTE_NAME);
            if (!isReference(raw) || !hasParent())
            {
                return;
            }

            const String id = raw.getBetween(REFERENCE_VALUE_OPENING, REFERENCE_VALUE_CLOSING).trim();
            if (id.isEmpty())
            {
                return;
            }

            for (Component* node = getParent(); node != nullptr; node = node->getParent())
            {
                const ReflectionFieldAccessor accessor = node->getField(id);
                if (accessor.isValid() && accessor.isType<bool>())
                {
                    void* instance = accessor.boundInstance != nullptr ? const_cast<void*>(accessor.boundInstance)
                                                                       : static_cast<void*>(node);

                    if (bool* target = accessor.getValue<bool>(instance))
                    {
                        *target = bIsChecked;
                    }

                    return;
                }

                if (node->isRoot())
                {
                    return;
                }
            }
        }

        void ButtonCheck::emitInput()
        {
            getMethod(getAttribute(ON_INPUT_ATTRIBUTE_NAME)).invoke();
        }

        bool ButtonCheck::parseChecked(const String& inValue, bool bInFallback) const
        {
            const String value = parseText(inValue).trim().toLower();
            if (value.isEmpty())
            {
                return bInFallback;
            }

            if (value.equals("true", "1", "yes", "checked"))
            {
                return true;
            }

            if (value.equals("false", "0", "no"))
            {
                return false;
            }

            return bInFallback;
        }
    }
}
