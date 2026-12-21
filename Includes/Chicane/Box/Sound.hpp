// .bsnd
// <Asset version="1" id="Hit">
//     <Value>base64</Value>
// </Asset>

#pragma once

#include "Chicane/Box.hpp"
#include "Chicane/Box/Asset.hpp"
#include "Chicane/Box/Sound/Raw.hpp"

namespace Chicane
{
    namespace Box
    {
        class CHICANE_BOX Sound : public Asset
        {
        public:
            // File
            static constexpr inline const char* EXTENSION = ".bsnd";

            // Tag
            static constexpr inline const char* TAG = "Sound";

        public:
            Sound(const FileSystem::Path& inFilepath);

            virtual ~Sound() = default;

        public:
            // Data
            const SoundRaw& getData() const;
            void setData(const FileSystem::Path& inFilepath);
            void setData(const SoundRaw& inData);

        private:
            // Fetch
            void fetchDataFromXML();
            void bakePreview();

        private:
            // Data
            SoundRaw m_data;
        };
    }
}
