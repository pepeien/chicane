#include "Chicane/Runtime/Scene/Object.reflected.hpp"

#include <algorithm>
#include <cstdint>
#include <cmath>
#include <stdexcept>

#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Math/Quat/QuatFloat.hpp"
#include "Chicane/Core/Math/Rotator.hpp"
#include "Chicane/Core/Math/Vec/Vec3.hpp"
#include "Chicane/Core/Script/Handle.hpp"
#include "Chicane/Core/Reflection/Enum/Enumerator/Info.hpp"
#include "Chicane/Core/Reflection/Enum/Registry.hpp"
#include "Chicane/Core/Reflection/Type/Field/Acessor.hpp"
#include "Chicane/Core/Reflection/Type/Registry.hpp"
#include "Chicane/Core/Xml.hpp"

#include "Chicane/Runtime/Instance.hpp"

#include "Chicane/Runtime/Scene.hpp"

namespace Chicane
{
    static String typeTail(const String& inName)
    {
        const std::size_t split = inName.lastOf(':');
        if (split == String::npos)
        {
            return inName;
        }

        return inName.substr(split + 1);
    }

    static const ReflectionEnumInfo* findEnum(const String& inTypeName)
    {
        ReflectionEnumRegistry& registry = ReflectionEnumRegistry::sInstance();
        if (const ReflectionEnumInfo* found = registry.find(inTypeName))
        {
            return found;
        }

        return registry.find(typeTail(inTypeName));
    }

    static void writeEnumValue(void* inAddress, std::size_t inSize, int inValue)
    {
        if (!inAddress)
        {
            return;
        }

        switch (inSize)
        {
        case 1:
            *static_cast<std::uint8_t*>(inAddress) = static_cast<std::uint8_t>(inValue);
            break;

        case 2:
            *static_cast<std::uint16_t*>(inAddress) = static_cast<std::uint16_t>(inValue);
            break;

        case 4:
            *static_cast<int*>(inAddress) = inValue;
            break;

        default:
            break;
        }
    }

    static bool applyEnum(const ReflectionFieldAccessor& inAccessor, void* inInstance, const String& inValue)
    {
        const ReflectionEnumInfo* info = findEnum(inAccessor.typeName);
        if (!info)
        {
            return false;
        }

        for (const ReflectionEnumeratorInfo& enumerator : info->enumerators)
        {
            if (!enumerator.name.equals(inValue) && !typeTail(enumerator.name).equals(inValue))
            {
                continue;
            }

            writeEnumValue(inAccessor.address(inInstance), inAccessor.size, enumerator.value);

            return true;
        }

        return false;
    }

    static bool isTransformAttribute(const String& inName)
    {
        return inName.equals(Object::RELATIVE_TRANSLATION_ATTRIBUTE_NAME,
                             Object::RELATIVE_ROTATION_ATTRIBUTE_NAME,
                             Object::RELATIVE_SCALE_ATTRIBUTE_NAME,
                             Object::ABSOLUTE_TRANSLATION_ATTRIBUTE_NAME,
                             Object::ABSOLUTE_ROTATION_ATTRIBUTE_NAME,
                             Object::ABSOLUTE_SCALE_ATTRIBUTE_NAME);
    }

    Object::Object()
        : Transformable(),
          Serializable(),
          m_bHasLoaded(false),
          m_bCanTick(false),
          m_bCanCollide(false),
          m_origin(ObjectOrigin::Instance),
          m_id(""),
          m_parent(nullptr),
          m_parentSubscription({}),
          m_attachments({}),
          m_bIsSpatialDirty(true),
          m_scene(nullptr)
    {
        bindAttributes();
        Script::Handle::add(this);
    }

    Object::~Object()
    {
        Script::Handle::remove(this);

        if (m_scene)
        {
            m_scene->clearLocalListeners(this);
        }

        detach();

        while (!m_attachments.empty())
        {
            m_attachments.back()->detach();
        }

        if (Drift::Engine* drift = getDrift())
        {
            drift->unbind(*this);
        }

        if (m_scene)
        {
            m_scene->removeSpatial(this);
        }
    }

    Instance* Object::getInstance() const
    {
        return m_scene ? m_scene->getInstance() : nullptr;
    }

    Box::Engine* Object::getBox() const
    {
        Instance* instance = getInstance();

        return instance ? &instance->getBox() : nullptr;
    }

    Kerb::Engine* Object::getKerb() const
    {
        Instance* instance = getInstance();

        return instance && instance->hasKerb() ? &instance->getKerb() : nullptr;
    }

    Drift::Engine* Object::getDrift() const
    {
        Instance* instance = getInstance();

        return instance ? &instance->getDrift() : nullptr;
    }

    Screech::Manager* Object::getScreech() const
    {
        Instance* instance = getInstance();

        return instance && instance->hasScreech() ? &instance->getScreech() : nullptr;
    }

    Smoke::Engine* Object::getSmoke() const
    {
        Instance* instance = getInstance();

        return instance ? &instance->getSmoke() : nullptr;
    }

    bool Object::beginRefresh()
    {
        if (!m_scene || m_scene->ownsObjects())
        {
            return true;
        }

        m_scene->runOnOwner([this]() { refresh(); });

        return false;
    }

    void Object::endRefresh()
    {}

    void Object::onRefresh()
    {
        Transformable::onRefresh();

        markSpatialDirty();
    }

    void Object::onAttributeChange(const String& inName, const String& inValue)
    {
        if (inName.equals(ID_ATTRIBUTE_NAME) || isTransformAttribute(inName) || inValue.isEmpty())
        {
            return;
        }

        applySerializedField(inName, inValue);
    }

    bool Object::canTick() const
    {
        return m_bCanTick;
    }

    const String& Object::getId() const
    {
        return m_id;
    }

    void Object::setId(const String& inId)
    {
        if (m_scene)
        {
            m_scene->setObjectId(this, inId);

            return;
        }

        m_id = inId;
    }

    std::uint64_t Object::listen(const String& inName, std::function<void(const SceneEvent&)> inCallback)
    {
        if (!m_scene)
        {
            return 0;
        }

        return m_scene->listen(this, inName, std::move(inCallback));
    }

    void Object::unlisten(std::uint64_t inToken)
    {
        if (!m_scene)
        {
            return;
        }

        m_scene->unsubscribe(inToken);
    }

    void Object::emit(const String& inName, const String& inData, float inMinRange, float inMaxRange)
    {
        if (!m_scene)
        {
            return;
        }

        m_scene->emitLocal(this, inName, inData, inMinRange, inMaxRange);
    }

    String Object::getTypeName() const
    {
        const ReflectionTypeInfo* type = ReflectionTypeRegistry::sInstance().find(typeid(*this));
        if (!type)
        {
            return String::sEmpty();
        }

        const String&     name  = type->getName();
        const std::size_t split = name.lastOf(':');
        if (split == String::npos)
        {
            return name;
        }

        return name.substr(split + 1);
    }

    bool Object::isTransient() const
    {
        return m_origin == ObjectOrigin::Transient;
    }

    bool Object::isNative() const
    {
        return m_origin == ObjectOrigin::Native;
    }

    ObjectOrigin Object::getOrigin() const
    {
        return m_origin;
    }

    void Object::setOrigin(ObjectOrigin inOrigin)
    {
        if (m_origin == inOrigin)
        {
            return;
        }

        const bool bWasNative = isNative();

        m_origin = inOrigin;

        if (!m_scene)
        {
            return;
        }

        if (!bWasNative && isNative())
        {
            m_scene->forgetId(this);

            return;
        }

        if (bWasNative && !isNative())
        {
            m_scene->rememberId(this);
        }
    }

    bool Object::isAttached() const
    {
        return m_parent != nullptr;
    }

    bool Object::isDescendantOf(const Object* inAncestor) const
    {
        if (!inAncestor)
        {
            return false;
        }

        for (const Object* current = m_parent; current; current = current->m_parent)
        {
            if (current == inAncestor)
            {
                return true;
            }
        }

        return false;
    }

    Object* Object::getParent() const
    {
        return m_parent;
    }

    const std::vector<Object*>& Object::getAttachments() const
    {
        return m_attachments;
    }

    void Object::attachTo(Object* inParent)
    {
        if (!inParent || inParent == this)
        {
            return;
        }

        if (isAncestorOf(inParent))
        {
            return;
        }

        if (isNative() && isAttached() && inParent != m_parent)
        {
            return;
        }

        if (isAttached())
        {
            detach();
        }

        m_parent = inParent;
        m_parent->addAttachment(this);

        m_parentSubscription = m_parent->watchChanges([this]() { setAbsolute(*m_parent); });

        setAbsolute(*m_parent);

        if (inParent->m_scene && m_scene != inParent->m_scene)
        {
            setScene(inParent->m_scene);
        }

        onAttachment(inParent);
    }

    void Object::detach()
    {
        if (!isAttached())
        {
            return;
        }

        m_parentSubscription.complete();

        Object* parent = m_parent;
        m_parent       = nullptr;
        parent->removeAttachment(this);
    }

    const Vec3& Object::getTranslation() const
    {
        return Transform::getTranslation();
    }

    void Object::setTranslation(const Vec3& inValue)
    {
        if (!isAttached())
        {
            setAbsoluteTranslation(inValue);

            return;
        }

        const Vec3 parentWorld = getAbsoluteTranslation();
        const Vec3 parentScale = getAbsoluteScale();
        const Vec3 delta       = inValue - parentWorld;
        const Vec3 local       = getAbsoluteRotation().get().inverse() * delta;

        const auto divide = [](float inValue, float inScale) -> float
        { return std::fabs(inScale) > 1e-8f ? inValue / inScale : inValue; };

        SpatialTransform::setRelativeTranslation(
            Vec3(divide(local.x, parentScale.x), divide(local.y, parentScale.y), divide(local.z, parentScale.z)));
    }

    void Object::setRelativeTranslation(const Vec3& inValue)
    {
        SpatialTransform::setRelativeTranslation(inValue);
    }

    void Object::lookAt(const Vec3& inTarget)
    {
        SpatialTransform::lookAt(inTarget);
    }

    const Vec3& Object::getCenter() const
    {
        return Transformable::getCenter();
    }

    const Vec3& Object::getTop() const
    {
        return Transformable::getTop();
    }

    const Vec3& Object::getBottom() const
    {
        return Transformable::getBottom();
    }

    const Vec3& Object::getSize() const
    {
        return getBounds().getSize();
    }

    void Object::setCanTick(bool bInCanTick)
    {
        m_bCanTick = bInCanTick;
    }

    void Object::tick(float inDeltaTime)
    {
        if (!canTick())
        {
            return;
        }

        onTick(inDeltaTime);
    }

    void Object::setIsTransient(bool bInIsTransient)
    {
        if (bInIsTransient)
        {
            m_origin = ObjectOrigin::Transient;

            return;
        }

        if (m_origin == ObjectOrigin::Transient)
        {
            m_origin = ObjectOrigin::Instance;
        }
    }

    void Object::notifyPropertyEdited(const String& inName)
    {
        onPropertyEdited(inName);
    }

    bool Object::applySerializedField(const String& inName, const String& inValue)
    {
        const ReflectionTypeInfo* type = ReflectionTypeRegistry::sInstance().find(typeid(*this));
        if (!type)
        {
            return false;
        }

        const ReflectionFieldAccessor accessor = type->resolve(inName);
        if (!accessor.isValid() || accessor.bIsIterable || accessor.bIsTransient || !accessor.address(this))
        {
            return false;
        }

        if (applyEnum(accessor, this, inValue))
        {
            notifyPropertyEdited(inName);

            return true;
        }

        const bool bPath = static_cast<bool>(accessor.isType<FileSystem::Path>());

        if (bPath)
        {
            accessor.set<FileSystem::Path>(this, FileSystem::Path(inValue));
        }

        const bool bString = !bPath && (accessor.isType<String>());

        if (bString)
        {
            accessor.set<String>(this, inValue);
        }

        const bool bBool = !bPath && !bString && (accessor.isType<bool>());

        if (bBool)
        {
            accessor.set<bool>(this, inValue.toBool() || inValue.equals("true", "1"));
        }

        const bool bFloat = !bPath && !bString && !bBool && (accessor.isType<float>());

        if (bFloat)
        {
            accessor.set<float>(this, std::stof(inValue.toStandard()));
        }

        const bool bVec3 = !bPath && !bString && !bBool && !bFloat && (accessor.isType<Vec3>());

        if (bVec3)
        {
            accessor.set<Vec3>(this, Xml::parseVec3(inValue, Vec3::sZero()));
        }

        const bool bRotator = !bPath && !bString && !bBool && !bFloat && !bVec3 && (accessor.isType<Rotator>());

        if (bRotator)
        {
            if (inValue.split(',').size() < 3)
            {
                return false;
            }

            accessor.set<Rotator>(this, Rotator(Xml::parseVec3(inValue, Vec3::sZero())));
        }

        const bool bInt = !bPath && !bString && !bBool && !bFloat && !bVec3 && !bRotator && (accessor.isType<int>());

        if (bInt)
        {
            accessor.set<int>(this, std::stoi(inValue.toStandard()));
        }

        if (!bPath && !bString && !bBool && !bFloat && !bVec3 && !bRotator && !bInt)
        {
            return false;
        }

        notifyPropertyEdited(inName);

        return true;
    }

    void Object::bindAttributes()
    {
        watchAttribute(ID_ATTRIBUTE_NAME,
                       [this](const String& inValue)
                       {
                           if (!inValue.isEmpty())
                           {
                               setId(inValue);
                           }
                       });

        watchAttribute(RELATIVE_TRANSLATION_ATTRIBUTE_NAME,
                       [this](const String& inValue)
                       {
                           if (!inValue.isEmpty())
                           {
                               setRelativeTranslation(Xml::parseVec3(inValue, Vec3::sZero()));
                           }
                       });

        watchAttribute(RELATIVE_ROTATION_ATTRIBUTE_NAME,
                       [this](const String& inValue)
                       {
                           if (!inValue.isEmpty())
                           {
                               setRelativeRotation(Xml::parseVec3(inValue, Vec3::sZero()));
                           }
                       });

        watchAttribute(RELATIVE_SCALE_ATTRIBUTE_NAME,
                       [this](const String& inValue)
                       {
                           if (!inValue.isEmpty())
                           {
                               setRelativeScale(Xml::parseVec3(inValue, Vec3::sOne()));
                           }
                       });

        watchAttribute(ABSOLUTE_TRANSLATION_ATTRIBUTE_NAME,
                       [this](const String& inValue)
                       {
                           if (!inValue.isEmpty())
                           {
                               setAbsoluteTranslation(Xml::parseVec3(inValue, Vec3::sZero()));
                           }
                       });

        watchAttribute(ABSOLUTE_ROTATION_ATTRIBUTE_NAME,
                       [this](const String& inValue)
                       {
                           if (!inValue.isEmpty())
                           {
                               setAbsoluteRotation(Xml::parseVec3(inValue, Vec3::sZero()));
                           }
                       });

        watchAttribute(ABSOLUTE_SCALE_ATTRIBUTE_NAME,
                       [this](const String& inValue)
                       {
                           if (!inValue.isEmpty())
                           {
                               setAbsoluteScale(Xml::parseVec3(inValue, Vec3::sOne()));
                           }
                       });
    }

    void Object::applyDefaultBounds()
    {
        addBounds(Bounds3D::sBox(DEFAULT_BOUNDS_SIZE));
    }

    void Object::setScene(Scene* inScene)
    {
        if (m_scene == inScene)
        {
            return;
        }

        if (m_scene)
        {
            m_scene->clearLocalListeners(this);
            m_scene->removeSpatial(this);
        }

        m_scene = inScene;
        markSpatialDirty();

        for (Object* attachment : m_attachments)
        {
            if (attachment)
            {
                attachment->setScene(inScene);
            }
        }
    }

    void Object::markSpatialDirty()
    {
        m_bIsSpatialDirty.store(true, std::memory_order_relaxed);
    }

    bool Object::consumeSpatialDirty()
    {
        return m_bIsSpatialDirty.exchange(false, std::memory_order_acq_rel);
    }

    void Object::addAttachment(Object* inObject)
    {
        if (!inObject)
        {
            return;
        }

        if (std::find(m_attachments.begin(), m_attachments.end(), inObject) != m_attachments.end())
        {
            return;
        }

        m_attachments.push_back(inObject);
    }

    void Object::removeAttachment(Object* inObject)
    {
        auto found = std::find(m_attachments.begin(), m_attachments.end(), inObject);
        if (found == m_attachments.end())
        {
            return;
        }

        m_attachments.erase(found);
    }

    bool Object::isAncestorOf(const Object* inObject) const
    {
        const Object* current = inObject ? inObject->m_parent : nullptr;
        while (current)
        {
            if (current == this)
            {
                return true;
            }

            current = current->m_parent;
        }

        return false;
    }
}
