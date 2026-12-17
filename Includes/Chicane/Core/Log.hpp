#pragma once

#include <deque>

#include "Chicane/Core.hpp"
#include "Chicane/Core/Color.hpp"
#include "Chicane/Core/Event/Observable.hpp"
#include "Chicane/Core/Event/Subscription.hpp"
#include "Chicane/Core/FileSystem.hpp"
#include "Chicane/Core/Log/Entry.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    namespace Log
    {
        using List             = std::deque<Entry>;
        using LogsObservable   = EventObservable<const List&>;
        using LogsSubscription = EventSubscription<const List&>;

        CHICANE_CORE List getLogs();

        CHICANE_CORE LogsSubscription watch(LogsSubscription::NextCallback     inNext,
                                            LogsSubscription::ErrorCallback    inError    = nullptr,
                                            LogsSubscription::CompleteCallback inComplete = nullptr);

        CHICANE_CORE void emmit(const String& inHexColor, const String& inIdentifier, const String& inMessage);

        template <typename... T>
        inline void emmit(const String& inHexColor, const String& inIdentifier, String inMessage, T... inParams)
        {
            emmit(inHexColor, inIdentifier, String::sSprint(inMessage, inParams...));
        }

        CHICANE_CORE void info(const String& inMessage);

        template <typename... T>
        inline void info(String inMessage, T... inParams)
        {
            info(String::sSprint(inMessage, inParams...));
        }

        CHICANE_CORE void warning(const String& inMessage);

        template <typename... T>
        inline void warning(String inMessage, T... inParams)
        {
            warning(String::sSprint(inMessage, inParams...));
        }

        CHICANE_CORE void error(const String& inMessage);

        template <typename... T>
        inline void error(String inMessage, T... inParams)
        {
            error(String::sSprint(inMessage, inParams...));
        }

        CHICANE_CORE void critical(const String& inMessage);

        template <typename... T>
        inline void critical(String inMessage, T... inParams)
        {
            critical(String::sSprint(inMessage, inParams...));
        }

        CHICANE_CORE void clear();

        CHICANE_CORE void dump();
        CHICANE_CORE void dump(const FileSystem::Path& inFilepath);
    }
}