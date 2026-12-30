#include "Chicane/Core/Tracer.hpp"

#if defined(CHICANE_TRACER)

    #if !defined(NOMINMAX)
        #define NOMINMAX
    #endif

    #if !defined(WIN32_LEAN_AND_MEAN)
        #define WIN32_LEAN_AND_MEAN
    #endif

    #include <tracy/TracyC.h>

#endif

namespace Chicane
{
    namespace
    {
        thread_local char t_tracerApplication[64] = {};
    }

    void Tracer::sMarkFrame()
    {
#if defined(CHICANE_TRACER)
        ___tracy_emit_frame_mark(nullptr);
#endif
    }

    void Tracer::sSetApplication(const char* inApplication)
    {
        t_tracerApplication[0] = '\0';

        if (!inApplication || inApplication[0] == '\0')
        {
            return;
        }

        std::size_t index = 0;
        while (inApplication[index] != '\0' && index + 1 < sizeof(t_tracerApplication))
        {
            t_tracerApplication[index] = inApplication[index];

            index++;
        }

        t_tracerApplication[index] = '\0';
    }

    void Tracer::sSetApplication(const String& inApplication)
    {
        sSetApplication(inApplication.toChar());
    }

    const char* Tracer::sGetApplication()
    {
        return t_tracerApplication;
    }

    void Tracer::sSetThreadName(const char* inName)
    {
#if defined(CHICANE_TRACER)
        if (!inName || inName[0] == '\0')
        {
            return;
        }

        ___tracy_set_thread_name(inName);
#endif
    }

    void Tracer::sSetThreadName(const String& inName)
    {
#if defined(CHICANE_TRACER)
        if (inName.isEmpty())
        {
            return;
        }

        sSetThreadName(inName.toChar());
#endif
    }
}
