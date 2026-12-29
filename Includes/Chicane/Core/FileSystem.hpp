#pragma once

#include <filesystem>
#include <vector>

#include "Chicane/Core.hpp"
#include "Chicane/Core/FileSystem/Item.hpp"
#include "Chicane/Core/FileSystem/Listing.hpp"
#include "Chicane/Core/FileSystem/Path.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace FileSystem
    {
        CHICANE_CORE Path executableDirectory();
        CHICANE_CORE Path resolve(const Path& inPath, const Path& inBase = {});

        CHICANE_CORE Path rootRelative(const Path& inPath);

        CHICANE_CORE bool exists(const Path& inPath, const Path& inBase = {});

        CHICANE_CORE std::vector<Item> ls(const Path& inDir = ".", std::uint32_t inDepth = 0);
        CHICANE_CORE void requestLs(const Path& inDir);
        CHICANE_CORE void pumpLs(std::vector<Listing>& outReady);

        CHICANE_CORE String readStringUnsigned(const Path& inFilepath);
        CHICANE_CORE std::vector<unsigned char> readUnsigned(const Path& inFilepath);
        CHICANE_CORE String readString(const Path& inFilepath);
        CHICANE_CORE std::vector<char> read(const Path& inFilepath);

        CHICANE_CORE void write(const String& inData, const Path& inFilepath);
        CHICANE_CORE void write(const std::vector<unsigned char>& inData, const Path& inFilepath);
        CHICANE_CORE void write(const std::vector<char>& inData, const Path& inFilepath);
    }
}