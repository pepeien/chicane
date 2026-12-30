#include "Chicane/Core/Serializable.hpp"

namespace Chicane
{
    Serializable::Serializable()
        : m_file(),
          m_attributes()
    {}

    void Serializable::load(const FileSystem::Path& inFilepath)
    {
        setFilepath(inFilepath);

        m_file.document = XmlDocument::sLoad(inFilepath);

        bindSource(m_file.document.getFirstChild());

        onAttributeSync();
    }

    void Serializable::onAttributeSync()
    {
        syncAttributes();
    }

    void Serializable::onAttributeChange(const String&, const String&)
    {
        return;
    }

    void Serializable::save()
    {
        save(m_file.filepath);
    }

    void Serializable::save(const FileSystem::Path& inFilepath)
    {
        setFilepath(inFilepath);
        writeAttributesToSource();
        m_file.document.save(inFilepath);
    }

    void Serializable::parse(const XmlNode& inNode)
    {
        m_file.document.reset();
        bindSource(inNode.isEmpty() ? XmlNode() : m_file.document.appendCopy(inNode));
        onAttributeSync();
    }

    XmlNode Serializable::createRoot(const String& inName)
    {
        m_file.document.reset();
        bindSource(m_file.document.appendChild(inName));
        onAttributeSync();

        return m_file.source;
    }

    const FileSystem::Path& Serializable::getFilepath() const
    {
        return m_file.filepath;
    }

    void Serializable::setFilepath(const FileSystem::Path& inFilepath)
    {
        m_file.filepath = inFilepath;
    }

    const XmlDocument& Serializable::getDocument() const
    {
        return m_file.document;
    }

    XmlDocument& Serializable::getDocument()
    {
        return m_file.document;
    }

    const XmlNode& Serializable::getSource() const
    {
        return m_file.source;
    }

    XmlNode& Serializable::getSource()
    {
        return m_file.source;
    }

    const Serializable::AttributeMap& Serializable::getAttributes() const
    {
        return m_attributes.values;
    }

    bool Serializable::hasAttribute(const String& inName) const
    {
        return m_attributes.values.find(inName) != m_attributes.values.end();
    }

    const String& Serializable::getAttribute(const String& inName) const
    {
        const auto found = m_attributes.values.find(inName);

        if (found == m_attributes.values.end())
        {
            return String::sEmpty();
        }

        return found->second;
    }

    void Serializable::setAttribute(const String& inName, const String& inValue)
    {
        if (inName.isEmpty())
        {
            return;
        }

        const auto found = m_attributes.values.find(inName);

        if (found != m_attributes.values.end() && found->second.equals(inValue))
        {
            return;
        }

        m_attributes.values[inName] = inValue;

        if (!m_file.source.isEmpty())
        {
            m_file.source.setAttribute(inName, inValue);
        }

        emitAttribute(inName, inValue);
    }

    void Serializable::removeAttribute(const String& inName)
    {
        if (!hasAttribute(inName))
        {
            return;
        }

        m_attributes.values.erase(inName);

        if (!m_file.source.isEmpty())
        {
            m_file.source.removeAttribute(inName);
        }

        emitAttribute(inName, String::sEmpty());
    }

    float Serializable::getFloat(const String& inName, float inFallback) const
    {
        if (!hasAttribute(inName))
        {
            return inFallback;
        }

        return Xml::parseFloat(getAttribute(inName), inFallback);
    }

    bool Serializable::getBool(const String& inName, bool bInFallback) const
    {
        if (!hasAttribute(inName))
        {
            return bInFallback;
        }

        return Xml::parseBool(getAttribute(inName), bInFallback);
    }

    std::uint32_t Serializable::getUint(const String& inName, std::uint32_t inFallback) const
    {
        if (!hasAttribute(inName))
        {
            return inFallback;
        }

        return Xml::parseUint(getAttribute(inName), inFallback);
    }

    String Serializable::getString(const String& inName, const String& inFallback) const
    {
        if (!hasAttribute(inName))
        {
            return inFallback;
        }

        return getAttribute(inName);
    }

    Vec3 Serializable::getVec3(const String& inName, const Vec3& inFallback) const
    {
        if (!hasAttribute(inName))
        {
            return inFallback;
        }

        return Xml::parseVec3(getAttribute(inName), inFallback);
    }

    Vec4 Serializable::getColor(const String& inName, const Vec4& inFallback) const
    {
        if (!hasAttribute(inName))
        {
            return inFallback;
        }

        return Xml::parseColor(getAttribute(inName), inFallback);
    }

    Serializable::AttributeSubscription Serializable::watchAttribute(
        const String& inName, const AttributeCallback& inCallback
    )
    {
        return m_attributes.watchers[inName].subscribe(inCallback).next(getAttribute(inName));
    }

    void Serializable::bindSource(const XmlNode& inNode)
    {
        m_file.source = inNode;
    }

    void Serializable::syncAttributes()
    {
        const AttributeMap previous = m_attributes.values;
        const AttributeMap next     = m_file.source.isEmpty() ? AttributeMap{} : m_file.source.getAttributes();

        m_attributes.values = next;

        for (const auto& [name, value] : previous)
        {
            if (next.find(name) != next.end())
            {
                continue;
            }

            emitAttribute(name, String::sEmpty());
        }

        for (const auto& [name, value] : next)
        {
            const auto found = previous.find(name);

            if (found != previous.end() && found->second.equals(value))
            {
                continue;
            }

            emitAttribute(name, value);
        }
    }

    void Serializable::emitAttribute(const String& inName, const String& inValue)
    {
        const auto found = m_attributes.watchers.find(inName);

        if (found != m_attributes.watchers.end())
        {
            found->second.next(inValue);
        }

        onAttributeChange(inName, inValue);
    }

    void Serializable::writeAttributesToSource()
    {
        if (m_file.source.isEmpty())
        {
            return;
        }

        for (const auto& [name, value] : m_attributes.values)
        {
            m_file.source.setAttribute(name, value);
        }
    }
}
