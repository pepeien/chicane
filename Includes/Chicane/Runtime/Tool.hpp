#pragma once

#include <memory>

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Tool/Flags.hpp"

namespace Chicane
{
    class Instance;
    struct InstanceCreateInfo;

    class CHICANE_RUNTIME Tool
    {
    public:
        virtual ~Tool();

    protected:
        virtual void onAttach(Instance& inInstance) = 0;
        virtual void onDetach(Instance& inInstance) = 0;

    public:
        bool hasInstance() const;
        bool isGuest() const;
        void attach(Instance& inInstance);
        void detach(Instance& inInstance);
        Instance& getInstance();
        const Instance& getInstance() const;
        Instance& getHost();
        const Instance& getHost() const;

    protected:
        void bind(Instance& inInstance);
        Instance& open(const InstanceCreateInfo& inCreateInfo);
        void close();

    private:
        // Flags
        ToolFlags                 m_flags = ToolFlags::None;

        // Instance
        Instance*                 m_host     = nullptr;
        Instance*                 m_instance = nullptr;
        std::unique_ptr<Instance> m_owned;
    };
}
