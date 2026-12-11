#pragma once

#include <Chicane/Core.hpp>

#if IS_WINDOWS
    #if defined(CHICANE_EDITOR_BUILD)
        #define CHICANE_EDITOR_API __declspec(dllexport)
    #else
        #define CHICANE_EDITOR_API __declspec(dllimport)
    #endif
#elif IS_LINUX
    #define CHICANE_EDITOR_API __attribute__((visibility("default")))
#else
    #define CHICANE_EDITOR_API
#endif
