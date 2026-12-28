#pragma once

#include <functional>
#include <memory>

#include "Chicane/Core.hpp"
#include "Chicane/Core/Event/Subscription/State.hpp"
#include "Chicane/Core/String.hpp"

namespace Chicane
{
    template <typename T = void*>
    class EventSubscription
    {
    public:
        using EmptyCallback    = std::function<void()>;
        using NextCallback     = std::function<void(T)>;
        using ErrorCallback    = std::function<void(const String&)>;
        using CompleteCallback = std::function<void()>;

    public:
        inline EventSubscription(EmptyCallback inNext, ErrorCallback inError, CompleteCallback inComplete)
            : EventSubscription([inNext](const T&) { inNext(); }, inError, inComplete)
        {}
        inline EventSubscription(NextCallback inNext, ErrorCallback inError, CompleteCallback inComplete)
            : m_state(std::make_shared<EventSubscriptionState<T>>())
        {
            m_state->next     = inNext;
            m_state->error    = inError;
            m_state->complete = inComplete;
        }
        inline EventSubscription()
            : m_state(std::make_shared<EventSubscriptionState<T>>())
        {}

    public:
        inline bool isCompleted() const
        {
            const std::shared_ptr<EventSubscriptionState<T>> state = m_state;

            return !state || state->bIsCompleted.load(std::memory_order_acquire);
        }
        inline EventSubscription<T> next() { return next(nullptr); }
        inline EventSubscription<T> next(const T& inData)
        {
            const std::shared_ptr<EventSubscriptionState<T>> state = m_state;
            if (!state || state->bIsCompleted.load(std::memory_order_acquire))
            {
                return *this;
            }

            if (state->next)
            {
                state->next(inData);
            }

            return *this;
        }
        inline EventSubscription<T> error(const String& inMessage)
        {
            const std::shared_ptr<EventSubscriptionState<T>> state = m_state;
            if (!state || state->bIsCompleted.load(std::memory_order_acquire))
            {
                return *this;
            }

            if (state->error)
            {
                state->error(inMessage);
            }

            return *this;
        }
        inline EventSubscription<T> complete()
        {
            const std::shared_ptr<EventSubscriptionState<T>> state = m_state;
            if (!state || state->bIsCompleted.exchange(true, std::memory_order_acq_rel))
            {
                return *this;
            }

            if (state->complete)
            {
                state->complete();
            }

            return *this;
        }

    private:
        std::shared_ptr<EventSubscriptionState<T>> m_state;
    };
}
