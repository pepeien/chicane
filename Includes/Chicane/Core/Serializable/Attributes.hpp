#pragma once

#include <unordered_map>

#include "Chicane/Core.hpp"
#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/String.hpp"
#include "Chicane/Core/Xml.hpp"

namespace Chicane
{
    struct CHICANE_CORE SerializableAttributes
    {
    public:
        using Map      = XmlNode::Attributes;
        using Watchers = std::unordered_map<String, EventObservable<String>>;

    public:
        Map      values;
        Watchers watchers;
    };
}
