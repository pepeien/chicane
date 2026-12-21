#include "Chicane/Runtime/Scene/Component.reflected.hpp"

namespace Chicane
{
    Component::Component()
        : Object(),
          m_flags(SceneComponentFlags::None)
    {}

    bool Component::isActive() const
    {
        return has(m_flags, SceneComponentFlags::Active);
    }

    void Component::activate()
    {
        m_flags |= SceneComponentFlags::Active;

        onActivation();
    }

    void Component::deactivate()
    {
        m_flags &= ~SceneComponentFlags::Active;

        onDeactivation();
    }
}