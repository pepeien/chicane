#pragma once

#include <atomic>
#include <optional>
#include <utility>

namespace Chicane
{
    template <typename T>
    struct MailboxNode
    {
    public:
        MailboxNode() = default;

        explicit MailboxNode(T inValue)
            : value(std::move(inValue))
        {}

    public:
        std::atomic<MailboxNode*> next = nullptr;
        std::optional<T>          value;
    };
}
