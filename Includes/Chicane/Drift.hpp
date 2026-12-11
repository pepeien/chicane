#pragma once

// Macros
#if defined(BUILD_SHARED)
    #if defined(_WIN32) || defined(__WIN32__) || defined(WIN32)
        #if defined(BUILD_EXPORT)
            #define CHICANE_DRIFT __declspec(dllexport)
        #else
            #define CHICANE_DRIFT __declspec(dllimport)
        #endif
    #elif defined(__GNUC__) || defined(__clang__)
        #define CHICANE_DRIFT __attribute__((visibility("default")))
    #else
        #define CHICANE_DRIFT
    #endif
#else
    #define CHICANE_DRIFT
#endif

namespace Chicane
{
    class Transformable;
    struct String;

    namespace Drift
    {
        struct Clip;
        class Engine;
    }
}
