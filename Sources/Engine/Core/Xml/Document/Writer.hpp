#pragma once

#include <string>

#include <pugixml.hpp>

namespace Chicane
{
    struct XmlDocumentWriter : pugi::xml_writer
    {
    public:
        void write(const void* inData, size_t inSize) override
        {
            data.append(static_cast<const char*>(inData), inSize);
        }

    public:
        std::string data;
    };
}
