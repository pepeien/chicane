#include "Chicane/Runtime/Application.hpp"

#include <algorithm>
#include <cstdlib>
#include <mutex>
#include <vector>

#include "Chicane/Core/Log.hpp"
#include "Chicane/Core/Program/Option.hpp"

namespace Chicane
{
    inline const std::vector<String> EMPTY_ARG_VALUES = {};

    static thread_local Application* t_current = nullptr;
    static std::mutex                g_applicationsMutex;
    static std::vector<Application*> g_applications;

    Application* Application::sFind()
    {
        if (t_current)
        {
            return t_current;
        }

        std::lock_guard<std::mutex> lock(g_applicationsMutex);

        if (!g_applications.empty())
        {
            return g_applications.front();
        }

        return nullptr;
    }

    Application& Application::sInstance()
    {
        Application* application = sFind();

        if (!application)
        {
            Log::error("No Application is running");
            std::abort();
        }

        return *application;
    }

    void Application::sBind(Application* inApplication)
    {
        t_current = inApplication;
    }

    Application* Application::sBound()
    {
        return t_current;
    }

    void Application::sRegister(Application* inApplication)
    {
        if (!inApplication)
        {
            return;
        }

        std::lock_guard<std::mutex> lock(g_applicationsMutex);

        if (std::find(g_applications.begin(), g_applications.end(), inApplication) == g_applications.end())
        {
            g_applications.push_back(inApplication);
        }
    }

    void Application::sUnregister(Application* inApplication)
    {
        if (!inApplication)
        {
            return;
        }

        std::lock_guard<std::mutex> lock(g_applicationsMutex);

        g_applications.erase(
            std::remove(g_applications.begin(), g_applications.end(), inApplication),
            g_applications.end()
        );
    }

    ApplicationArgs Application::sParseArgs(int inArgCount, char* inArgValues[])
    {
        ApplicationArgs args;

        for (int i = 1; i < inArgCount; ++i)
        {
            const String arg = inArgValues[i] ? inArgValues[i] : "";

            if (arg.isEmpty())
            {
                continue;
            }

            if (!arg.startsWith(ProgramOption::EXTENDED_PREFIX))
            {
                args[""].push_back(arg);

                continue;
            }

            String name = arg.substr(2);

            if (name.isEmpty())
            {
                continue;
            }

            if (name.contains("="))
            {
                const std::size_t equals = name.find("=");
                const String      key    = name.substr(0, equals);
                const String      value  = name.substr(equals + 1);

                if (!key.isEmpty())
                {
                    args[key].push_back(value);
                }

                continue;
            }

            std::vector<String>& values = args[name];
            while (i + 1 < inArgCount && inArgValues[i + 1] &&
                   !String(inArgValues[i + 1]).startsWith(ProgramOption::SHORT_PREFIX))
            {
                values.emplace_back(inArgValues[++i]);
            }
        }

        return args;
    }

    Application::Application()
        : m_args({}),
          m_instance(std::make_unique<Instance>(*this))
    {
        sBind(this);
        sRegister(this);
    }

    Application::Application(int inArgCount, char* inArgValues[])
        : m_args(sParseArgs(inArgCount, inArgValues)),
          m_instance(std::make_unique<Instance>(*this))
    {
        sBind(this);
        sRegister(this);
    }

    Application::~Application()
    {
        if (m_instance)
        {
            m_instance->stop();
        }

        sUnregister(this);

        if (t_current == this)
        {
            t_current = nullptr;
        }
    }

    Instance& Application::getHost()
    {
        return *m_instance;
    }

    const Instance& Application::getHost() const
    {
        return *m_instance;
    }

    const ApplicationArgs& Application::getArgs() const
    {
        return m_args;
    }

    bool Application::hasArg(const String& inName) const
    {
        return m_args.find(inName) != m_args.end();
    }

    const std::vector<String>& Application::getArgValues(const String& inName) const
    {
        const auto found = m_args.find(inName);

        if (found == m_args.end())
        {
            return EMPTY_ARG_VALUES;
        }

        return found->second;
    }

    std::vector<FileSystem::Path> Application::getArgPaths(const String& inName) const
    {
        std::vector<FileSystem::Path> paths;

        for (const String& value : getArgValues(inName))
        {
            if (value.isEmpty())
            {
                continue;
            }

            paths.emplace_back(value);
        }

        return paths;
    }
}
