#pragma once

// Macros
#if defined(BUILD_SHARED)
    #if defined(_WIN32) || defined(__WIN32__) || defined(WIN32)
        #if defined(BUILD_EXPORT)
            #define CHICANE_BOX __declspec(dllexport)
        #else
            #define CHICANE_BOX __declspec(dllimport)
        #endif
    #elif defined(__GNUC__) || defined(__clang__)
        #define CHICANE_BOX __attribute__((visibility("default")))
    #else
        #define CHICANE_BOX
    #endif
#else
    #define CHICANE_BOX
#endif

#include "Chicane/Box/Asset/Load.hpp"

#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"
#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Box
    {
        class AssetPreview;
        class Asset;
        class Engine;

        using AssetObservable     = EventObservable<const class Asset*>;
        using AssetSubscription   = EventSubscription<const class Asset*>;
        using PreviewObservable   = EventObservable<const AssetPreview*>;
        using PreviewSubscription = EventSubscription<const AssetPreview*>;
    }
}
