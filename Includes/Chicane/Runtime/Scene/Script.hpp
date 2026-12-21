#pragma once

#include <cstdint>
#include <vector>

#include "Chicane/Core/FileSystem/Path.hpp"
#include "Chicane/Core/Script/Context.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Script/Flags.hpp"
#include "Chicane/Runtime/Scene/Script/Subscription.hpp"

struct lua_State;

namespace Chicane
{
    class Scene;

    class CHICANE_RUNTIME SceneScript
    {
    public:
        static constexpr inline const char* EXTENSION = ".stew";

    public:
        explicit SceneScript(Scene* inScene);
        ~SceneScript();

    public:
        bool load(const FileSystem::Path& inPath);
        bool callGlobal(const String& inName);
        bool isBound() const;
        void tick(float inDelta);
        void setOnLoad(int inRef);
        void setOnTick(int inRef);
        std::uint64_t subscribe(const String& inName, int inRef);
        std::uint64_t subscribe(const String& inId, const String& inName, int inRef);
        std::uint64_t listen(const String& inId, const String& inName, int inRef);
        void unsubscribe(std::uint64_t inToken);
        Scene* scene() const;
        Script::Context& context();

    private:
        void bind();
        void clearSubscriptions();

    private:
        // Flags
        SceneScriptFlags                     m_flags;

        // Scene
        Scene*                               m_scene;

        // Runtime
        Script::Context                      m_context;
        int                                  m_onLoad;
        int                                  m_onTick;

        // Event
        std::vector<SceneScriptSubscription> m_subscriptions;
    };
}
