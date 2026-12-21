#pragma once

#include <functional>

#include "Chicane/Core.hpp"
#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"
#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Math/Vec/Vec3.hpp"
#include "Chicane/Core/Math/Vec/Vec4.hpp"
#include "Chicane/Core/Serializable/Attributes.hpp"
#include "Chicane/Core/Serializable/File.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Xml.hpp"

namespace Chicane
{
    class CHICANE_CORE Serializable
    {
    public:
        using AttributeMap          = SerializableAttributes::Map;
        using AttributeCallback     = std::function<void(const String&)>;
        using AttributeObservable   = EventObservable<String>;
        using AttributeSubscription = EventSubscription<String>;
        using Watchers              = SerializableAttributes::Watchers;

    public:
        Serializable();
        virtual ~Serializable()           = default;
        Serializable(const Serializable&) = delete;
        Serializable(Serializable&&)      = default;

    public:
        Serializable& operator=(const Serializable&) = delete;
        Serializable& operator=(Serializable&&)      = default;

    public:
        virtual void onAttributeSync();

    protected:
        virtual void onAttributeChange(const String& inName, const String& inValue);

    public:
        // Status
        bool hasAttribute(const String& inName) const;

        // Lifecycle
        void load(const FileSystem::Path& inFilepath);
        void save();
        void save(const FileSystem::Path& inFilepath);
        void parse(const XmlNode& inNode);
        XmlNode createRoot(const String& inName);

        // File
        const FileSystem::Path& getFilepath() const;
        void setFilepath(const FileSystem::Path& inFilepath);
        const XmlDocument& getDocument() const;
        XmlDocument& getDocument();
        const XmlNode& getSource() const;
        XmlNode& getSource();

        // Attributes
        const AttributeMap& getAttributes() const;
        const String& getAttribute(const String& inName) const;
        void setAttribute(const String& inName, const String& inValue);
        void removeAttribute(const String& inName);
        bool getBool(const String& inName, bool bInFallback) const;
        float getFloat(const String& inName, float inFallback) const;
        std::uint32_t getUint(const String& inName, std::uint32_t inFallback) const;
        String getString(const String& inName, const String& inFallback) const;
        Vec3 getVec3(const String& inName, const Vec3& inFallback) const;
        Vec4 getColor(const String& inName, const Vec4& inFallback) const;

        // Event
        AttributeSubscription watchAttribute(const String& inName, const AttributeCallback& inCallback);

    protected:
        void bindSource(const XmlNode& inNode);
        void syncAttributes();
        void emitAttribute(const String& inName, const String& inValue);
        void writeAttributesToSource();

    protected:
        // File
        SerializableFile       m_file;

        // Attributes
        SerializableAttributes m_attributes;
    };
}
