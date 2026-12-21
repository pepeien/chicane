#pragma once

#include "Chicane/Core.hpp"
#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Xml.hpp"

namespace Chicane
{
    struct CHICANE_CORE SerializableFile
    {
    public:
        FileSystem::Path filepath;
        XmlDocument      document;
        XmlNode          source;
    };
}
