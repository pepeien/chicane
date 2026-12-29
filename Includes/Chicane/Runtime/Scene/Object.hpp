#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <vector>

#include "Chicane/Core/Event/Subscription.hpp"
#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/Serializable.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Transformable.hpp"

#include "Chicane/Box/Engine.hpp"
#include "Chicane/Drift/Engine.hpp"
#include "Chicane/Kerb/Engine.hpp"
#include "Chicane/Screech/Engine.hpp"
#include "Chicane/Smoke/Engine.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Event.hpp"
#include "Chicane/Runtime/Scene/Object/Flags.hpp"
#include "Chicane/Runtime/Scene/Object/Origin.hpp"

namespace Chicane
{
    class Instance;
    class Scene;

    CH_TYPE(Manual)
    class CHICANE_RUNTIME Object : public Transformable, public Serializable
    {
        friend Scene;

    public:
        static constexpr inline const char* ID_ATTRIBUTE_NAME                   = "id";
        static constexpr inline const char* RELATIVE_TRANSLATION_ATTRIBUTE_NAME = "relativeTranslation";
        static constexpr inline const char* RELATIVE_ROTATION_ATTRIBUTE_NAME    = "relativeRotation";
        static constexpr inline const char* RELATIVE_SCALE_ATTRIBUTE_NAME       = "relativeScale";
        static constexpr inline const char* ABSOLUTE_TRANSLATION_ATTRIBUTE_NAME = "absoluteTranslation";
        static constexpr inline const char* ABSOLUTE_ROTATION_ATTRIBUTE_NAME    = "absoluteRotation";
        static constexpr inline const char* ABSOLUTE_SCALE_ATTRIBUTE_NAME       = "absoluteScale";
        static constexpr inline const float DEFAULT_BOUNDS_SIZE                 = 1.0f;

    public:
        Object();
        virtual ~Object();

    protected:
        inline virtual void onLoad() { return; }
        inline virtual void onUnload() { return; }
        inline virtual void onTick(float inDeltaTime) { return; }
        inline virtual void onPropertyEdited(const String& inName) { return; }
        inline virtual void onAttachment(Object* inParent) { return; }

    protected:
        bool beginRefresh() override;
        void endRefresh() override;
        void onRefresh() override;
        void onAttributeChange(const String& inName, const String& inValue) override;

    public:
        CH_FUNCTION()
        bool canTick() const;

        CH_FUNCTION()
        bool isTransient() const;

        CH_FUNCTION()
        bool isNative() const;

        CH_FUNCTION()
        bool isAttached() const;

        CH_FUNCTION()
        bool isDescendantOf(const Object* inAncestor) const;

        bool applySerializedField(const String& inName, const String& inValue);
        using SpatialTransform::setRelativeTranslation;

        CH_FUNCTION()
        const String& getId() const;

        CH_FUNCTION()
        void setId(const String& inId);

        CH_FUNCTION()
        String getTypeName() const;

        ObjectOrigin getOrigin() const;
        void setOrigin(ObjectOrigin inOrigin);

        CH_FUNCTION()
        Object* getParent() const;

        CH_FUNCTION()
        const std::vector<Object*>& getAttachments() const;

        CH_FUNCTION()
        void attachTo(Object* inParent);

        CH_FUNCTION()
        void detach();

        CH_FUNCTION()
        const Vec3& getTranslation() const;

        CH_FUNCTION()
        void setTranslation(const Vec3& inValue);

        CH_FUNCTION()
        void setRelativeTranslation(const Vec3& inValue);

        CH_FUNCTION()
        void lookAt(const Vec3& inTarget);

        CH_FUNCTION()
        void emit(const String& inName, const String& inData, float inMinRange, float inMaxRange);

        CH_FUNCTION()
        const Vec3& getCenter() const;

        CH_FUNCTION()
        const Vec3& getTop() const;

        CH_FUNCTION()
        const Vec3& getBottom() const;

        CH_FUNCTION()
        const Vec3& getSize() const;

        std::uint64_t listen(const String& inName, std::function<void(const SceneEvent&)> inCallback);
        void unlisten(std::uint64_t inToken);
        void setCanTick(bool bInCanTick);
        void tick(float inDeltaTime);
        void setIsTransient(bool bInIsTransient);
        void notifyPropertyEdited(const String& inName);
        template <typename T = Scene>
        T* getScene() const
        {
            if (!m_scene)
            {
                return nullptr;
            }

            return static_cast<T*>(m_scene);
        }
        Instance* getInstance() const;
        Box::Engine* getBox() const;
        Kerb::Engine* getKerb() const;
        Drift::Engine* getDrift() const;
        Screech::Engine* getScreech() const;
        Smoke::Engine* getSmoke() const;

    protected:
        void bindAttributes();
        void applyDefaultBounds();

    private:
        bool consumeSpatialDirty();
        bool isAncestorOf(const Object* inObject) const;
        void setScene(Scene* inScene);
        void markSpatialDirty();
        void addAttachment(Object* inObject);
        void removeAttachment(Object* inObject);

    protected:
        // Flags
        ObjectFlags          m_flags;

        // Origin
        ObjectOrigin         m_origin;

        // Identity
        String               m_id;

        // Hierarchy
        Object*              m_parent;
        EventSubscription<>  m_parentSubscription;
        std::vector<Object*> m_attachments;

    private:
        // Spatial
        std::atomic<bool> m_bIsSpatialDirty;

        // Scene
        Scene*            m_scene;
    };
}
