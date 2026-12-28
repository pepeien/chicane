#pragma once

#include <memory>

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Application/Args.hpp"
#include "Chicane/Runtime/Instance.hpp"
#include "Chicane/Core/FileSystem/Path.hpp"

namespace Chicane
{
    class CHICANE_RUNTIME Application
    {
    public:
        static Application* sFind();
        static Application& sInstance();
        static void sBind(Application* inApplication);
        static Application* sBound();

    private:
        static ApplicationArgs sParseArgs(int inArgCount, char* inArgValues[]);
        static void sRegister(Application* inApplication);
        static void sUnregister(Application* inApplication);

    public:
        Application();
        Application(int inArgCount, char* inArgValues[]);
        virtual ~Application();
        Application(const Application&) = delete;
        Application(Application&&)      = delete;

    public:
        Application& operator=(const Application&) = delete;
        Application& operator=(Application&&)      = delete;

    public:
        // Args
        bool hasArg(const String& inName) const;
        const ApplicationArgs& getArgs() const;
        const std::vector<String>& getArgValues(const String& inName) const;
        std::vector<FileSystem::Path> getArgPaths(const String& inName) const;

        // Instance
        Instance& getHost();
        const Instance& getHost() const;

    protected:
        // Args
        ApplicationArgs           m_args;

        // Instance
        std::unique_ptr<Instance> m_instance;
    };
}
