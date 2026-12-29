#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include "Chicane/Core/Reflection.hpp"
#include "Chicane/Core/String.hpp"

#include "Chicane/Runtime.hpp"
#include "Chicane/Runtime/Scene/Component.hpp"
#include "Chicane/Runtime/Scene/Component/Instructor/Flags.hpp"
#include "Chicane/Runtime/Scene/Component/Instructor/Mark.hpp"
#include "Chicane/Runtime/Scene/Component/Instructor/State.hpp"
#include "Chicane/Runtime/Scene/Navigation.hpp"

namespace Chicane
{
    CH_TYPE(Manual, Group = "Component | Instructor")
    class CHICANE_RUNTIME CInstructor : public Component
    {
    public:
        static constexpr inline const char* EVENT_MOVE    = "move";
        static constexpr inline const char* EVENT_PATROL  = "patrol";
        static constexpr inline const char* EVENT_IDLE    = "idle";
        static constexpr inline const char* EVENT_STOP    = "stop";
        static constexpr inline const char* EVENT_ARRIVED = "arrived";
        static constexpr inline const char* EVENT_STATE   = "state";

    public:
        CH_CONSTRUCTOR()
        CInstructor();
        ~CInstructor() override;

    protected:
        void onLoad() override;
        void onUnload() override;
        void onTick(float inDeltaTime) override;
        void onActivation() override;
        void onDeactivation() override;
        void onAttachment(Object* inParent) override;

    public:
        CH_FUNCTION()
        void setMoveScale(float inScale);

        CH_FUNCTION()
        void setCellSize(float inSize);

        CH_FUNCTION()
        void setAgentRadius(float inRadius);

        CH_FUNCTION()
        void setAcceptance(float inRadius);

        CH_FUNCTION()
        void addWaypoint(const Vec3& inPoint);

        CH_FUNCTION()
        void clearWaypoints();

        CH_FUNCTION()
        void moveTo(const Vec3& inPoint);

        CH_FUNCTION()
        void patrol();

        CH_FUNCTION()
        void idle();

        CH_FUNCTION()
        String getStateName() const;

        void collectPath(std::vector<Vec3>& outPoints) const;
        void addWaypoint(const String& inActorId);
        void moveTo(const String& inActorId);
        InstructorState getState() const;
        std::uint64_t watch(const String& inName, std::function<void(const String&)> inCallback);

    private:
        bool resolveMark(const InstructorMark& inMark, Vec3& outPoint) const;
        bool syncGoal();
        bool claimWaypoint(std::size_t inIndex);
        bool atGoal() const;
        Object* host() const;
        const String& listenId() const;
        void ensureEvents();
        void bind(const String& inId);
        void clearEvents();
        void onAddressedEvent(const String& inName, const String& inData);
        void publish(const String& inName, const String& inData) const;
        void setState(InstructorState inState);
        void rebuildPath();
        void consumePath();
        void steer();
        void halt();
        void drive(const Vec3& inDirection);
        void advancePatrol(bool bInHasArrived);
        float halfHeight() const;
        String goalLabel() const;

    private:
        // Flags
        InstructorFlags             m_flags;

        // State
        InstructorState             m_state;

        // Goal
        InstructorMark              m_goal;
        std::vector<InstructorMark> m_waypoints;
        std::size_t                 m_waypointIndex;

        // Path
        Navigation::Path            m_path;
        std::size_t                 m_pathIndex;
        float                       m_sinceRepath;

        // Settings
        float                       m_moveScale;
        float                       m_cellSize;
        float                       m_agentRadius;
        float                       m_acceptance;
        float                       m_delta;

        // Event
        String                      m_listenedId;
        String                      m_listenedSelf;
        std::vector<std::uint64_t>  m_eventTokens;
        std::vector<std::uint64_t>  m_watchTokens;
    };
}
