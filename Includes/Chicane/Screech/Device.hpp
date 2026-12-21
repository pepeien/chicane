#pragma once

#include "Chicane/Core/String.hpp"

#include "Chicane/Screech.hpp"
#include "Chicane/Screech/Device/Flags.hpp"
#include "Chicane/Screech/Device/Format.hpp"
#include "Chicane/Screech/Device/Formats.hpp"
#include "Chicane/Screech/Device/Id.hpp"
#include "Chicane/Screech/Device/Type.hpp"

namespace Chicane
{
    namespace Screech
    {
        // Extracted from `miniaudio/ma_device_info`
        struct CHICANE_SCREECH Device
        {
        public:
            Device(void* inData, DeviceType inType);
            Device();

        public:
            void* getInstance() const;

        private:
            // Flags
            DeviceFlags   m_flags;

            // Instance
            void*         m_instance;

            // Identity
            String        m_name;
            DeviceId      m_id;
            DeviceType    m_type;

            // Format
            DeviceFormats m_formats;
        };
    }
}