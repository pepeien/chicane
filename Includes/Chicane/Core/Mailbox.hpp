#pragma once

#include <atomic>
#include <utility>
#include <vector>

#include "Chicane/Core/Mailbox/Node.hpp"

namespace Chicane
{
    template <typename T>
    class Mailbox
    {
    public:
        Mailbox()
        {
            MailboxNode<T>* stub = new MailboxNode<T>();
            m_head.store(stub, std::memory_order_relaxed);
            m_tail = stub;
        }
        Mailbox(const Mailbox&)            = delete;
        Mailbox(Mailbox&&)                 = delete;
        ~Mailbox()
        {
            drain();
            delete m_tail;
            m_tail = nullptr;
        }

    public:
        Mailbox& operator=(const Mailbox&) = delete;
        Mailbox& operator=(Mailbox&&)      = delete;

    public:
        void push(T inValue)
        {
            MailboxNode<T>* node     = new MailboxNode<T>(std::move(inValue));
            MailboxNode<T>* previous = m_head.exchange(node, std::memory_order_acq_rel);
            previous->next.store(node, std::memory_order_release);
        }
        std::vector<T> drain()
        {
            std::vector<T> result;
            MailboxNode<T>* tail = m_tail;

            for (;;)
            {
                MailboxNode<T>* next = tail->next.load(std::memory_order_acquire);
                if (!next)
                {
                    break;
                }

                result.push_back(std::move(*next->value));
                delete tail;
                tail = next;
            }

            m_tail = tail;

            return result;
        }

    private:
        std::atomic<MailboxNode<T>*> m_head = nullptr;
        MailboxNode<T>*              m_tail = nullptr;
    };
}
