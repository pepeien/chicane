#pragma once

#include <algorithm>
#include <functional>
#include <mutex>
#include <vector>

#include "Chicane/Core.hpp"
#include "Chicane/Core/Event/Subscription.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    template <typename T = void*>
    class EventObservable
    {
    public:
        using EmptyCallback    = std::function<void()>;
        using NextCallback     = std::function<void(T)>;
        using ErrorCallback    = std::function<void(const String&)>;
        using CompleteCallback = std::function<void()>;

    public:
        inline EventObservable()
            : m_subscriptions({})
        {}
        inline EventObservable(const EventObservable& inOther)
        {
            std::lock_guard<std::mutex> lock(inOther.m_mutex);
            m_subscriptions = inOther.m_subscriptions;
        }
        inline EventObservable(EventObservable&& inOther) noexcept
        {
            std::lock_guard<std::mutex> lock(inOther.m_mutex);
            m_subscriptions = std::move(inOther.m_subscriptions);
        }
        inline ~EventObservable()
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_subscriptions.clear();
        }

        inline EventObservable& operator=(const EventObservable& inOther)
        {
            if (this == &inOther)
            {
                return *this;
            }

            std::scoped_lock lock(m_mutex, inOther.m_mutex);
            m_subscriptions = inOther.m_subscriptions;

            return *this;
        }
        inline EventObservable& operator=(EventObservable&& inOther) noexcept
        {
            if (this == &inOther)
            {
                return *this;
            }

            std::scoped_lock lock(m_mutex, inOther.m_mutex);
            m_subscriptions = std::move(inOther.m_subscriptions);

            return *this;
        }

    public:
        inline bool isEmpty() const
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            for (const EventSubscription<T>& subscription : m_subscriptions)
            {
                if (!subscription.isCompleted())
                {
                    return false;
                }
            }

            return true;
        }
        inline EventSubscription<T> subscribe(
            EmptyCallback inNext, ErrorCallback inError = nullptr, CompleteCallback inComplete = nullptr
        )
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_subscriptions.push_back(EventSubscription<T>(inNext, inError, inComplete));

            return m_subscriptions.back();
        }
        inline EventSubscription<T> subscribe(
            NextCallback inNext, ErrorCallback inError = nullptr, CompleteCallback inComplete = nullptr
        )
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_subscriptions.push_back(EventSubscription<T>(inNext, inError, inComplete));

            return m_subscriptions.back();
        }
        inline void next() { next(nullptr); }
        inline void next(const T& inData)
        {
            const std::vector<EventSubscription<T>> live = snapshot();
            for (EventSubscription<T> subscription : live)
            {
                subscription.next(inData);
            }

            compact();
        }
        inline void error(const String& inMessage)
        {
            const std::vector<EventSubscription<T>> live = snapshot();
            for (EventSubscription<T> subscription : live)
            {
                subscription.error(inMessage);
            }

            compact();
        }
        inline void complete()
        {
            const std::vector<EventSubscription<T>> live = snapshot();
            for (EventSubscription<T> subscription : live)
            {
                subscription.complete();
            }

            compact();
        }

    private:
        inline std::vector<EventSubscription<T>> snapshot() const
        {
            std::lock_guard<std::mutex> lock(m_mutex);

            return m_subscriptions;
        }
        inline void compact()
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_subscriptions.erase(
                std::remove_if(
                    m_subscriptions.begin(),
                    m_subscriptions.end(),
                    [](const EventSubscription<T>& subscription) { return subscription.isCompleted(); }
                ),
                m_subscriptions.end()
            );
        }

    private:
        mutable std::mutex                m_mutex;
        std::vector<EventSubscription<T>> m_subscriptions;
    };
}
