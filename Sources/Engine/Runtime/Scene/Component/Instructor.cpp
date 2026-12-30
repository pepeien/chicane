#include "Chicane/Runtime/Scene/Component/Instructor.reflected.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

#include "Chicane/Core/Xml.hpp"

#include "Chicane/Runtime/Scene.hpp"
#include "Chicane/Runtime/Scene/Actor.hpp"

namespace Chicane
{
    namespace
    {
        constexpr float REPATH_SECONDS = 0.35f;
        constexpr float MOVE_STEP      = 0.016f;

        bool isNumber(const String& inValue)
        {
            const String value = inValue.trim();

            if (value.isEmpty())
            {
                return false;
            }

            char*       end   = nullptr;
            const char* start = value.toChar();

            std::strtof(start, &end);

            return end != nullptr && end != start && *end == '\0';
        }

        bool tryParsePoint(const String& inValue, Vec3& outPoint)
        {
            const String              value = inValue.trim();
            const std::vector<String> parts = value.split(',');

            if (parts.size() < 3 || !isNumber(parts[0]) || !isNumber(parts[1]) || !isNumber(parts[2]))
            {
                return false;
            }

            outPoint = Xml::parseVec3(value, Vec3::sZero());

            return true;
        }

        float flatDistance(const Vec3& inFrom, const Vec3& inTo)
        {
            const float x = inTo.x - inFrom.x;
            const float y = inTo.y - inFrom.y;

            return std::sqrt((x * x) + (y * y));
        }

        bool sameId(const String& inLeft, const String& inRight)
        {
            if (inLeft.isEmpty() || inRight.isEmpty())
            {
                return inLeft.isEmpty() && inRight.isEmpty();
            }

            return inLeft.equals(inRight);
        }
    }

    CInstructor::CInstructor()
        : Component(),
          m_state(InstructorState::Idle),
          m_goal(),
          m_waypoints({}),
          m_waypointIndex(0),
          m_path(),
          m_pathIndex(0),
          m_sinceRepath(0.0f),
          m_flags(InstructorFlags::None),
          m_moveScale(2.5f),
          m_cellSize(1.0f),
          m_agentRadius(0.35f),
          m_acceptance(0.45f),
          m_delta(0.0f),
          m_listenedId(String::sEmpty()),
          m_listenedSelf(String::sEmpty()),
          m_eventTokens({}),
          m_watchTokens({})
    {}

    CInstructor::~CInstructor()
    {
        if (Scene* scene = getScene())
        {
            for (std::uint64_t token : m_eventTokens)
            {
                scene->unsubscribe(token);
            }

            for (std::uint64_t token : m_watchTokens)
            {
                scene->unsubscribe(token);
            }
        }

        m_eventTokens.clear();
        m_watchTokens.clear();

        m_listenedId   = String::sEmpty();
        m_listenedSelf = String::sEmpty();
    }

    void CInstructor::onLoad()
    {
        activate();
    }

    void CInstructor::onUnload()
    {
        clearEvents();

        if (Scene* scene = getScene())
        {
            for (std::uint64_t token : m_watchTokens)
            {
                scene->unsubscribe(token);
            }
        }

        m_watchTokens.clear();
        deactivate();
    }

    void CInstructor::onActivation()
    {
        setCanTick(true);
        ensureEvents();
    }

    void CInstructor::onDeactivation()
    {
        halt();
        setCanTick(false);
    }

    void CInstructor::onAttachment(Object*)
    {
        ensureEvents();
    }

    void CInstructor::setMoveScale(float inScale)
    {
        m_moveScale = std::max(0.0f, inScale);
    }

    void CInstructor::setCellSize(float inSize)
    {
        m_cellSize = std::max(0.05f, inSize);
        m_flags |= InstructorFlags::PathDirty;
        m_sinceRepath = REPATH_SECONDS;
    }

    void CInstructor::setAgentRadius(float inRadius)
    {
        m_agentRadius = std::max(0.0f, inRadius);
        m_flags |= InstructorFlags::PathDirty;
        m_sinceRepath = REPATH_SECONDS;
    }

    void CInstructor::setAcceptance(float inRadius)
    {
        m_acceptance = std::max(0.05f, inRadius);
    }

    void CInstructor::addWaypoint(const Vec3& inPoint)
    {
        InstructorMark mark;
        mark.point = inPoint;
        m_waypoints.push_back(mark);
    }

    void CInstructor::addWaypoint(const String& inActorId)
    {
        if (inActorId.isEmpty())
        {
            return;
        }

        InstructorMark mark;
        mark.actorId = inActorId;
        m_waypoints.push_back(mark);
    }

    void CInstructor::clearWaypoints()
    {
        m_waypoints.clear();

        m_waypointIndex = 0;

        if (m_state == InstructorState::Patrol)
        {
            idle();
        }
    }

    void CInstructor::moveTo(const Vec3& inPoint)
    {
        m_goal.point   = inPoint;
        m_goal.actorId = String::sEmpty();
        m_flags |= InstructorFlags::PathDirty;
        m_sinceRepath = REPATH_SECONDS;
        m_pathIndex   = 0;

        setState(InstructorState::Move);
    }

    void CInstructor::moveTo(const String& inActorId)
    {
        if (inActorId.isEmpty())
        {
            idle();

            return;
        }

        m_goal.point   = Vec3::sZero();
        m_goal.actorId = inActorId;
        m_flags |= InstructorFlags::PathDirty;
        m_sinceRepath = REPATH_SECONDS;
        m_pathIndex   = 0;

        setState(InstructorState::Move);
    }

    void CInstructor::patrol()
    {
        const std::size_t count = m_waypoints.size();

        for (std::size_t index = 0; index < count; ++index)
        {
            if (!claimWaypoint(index))
            {
                continue;
            }

            setState(InstructorState::Patrol);

            return;
        }

        idle();
    }

    void CInstructor::idle()
    {
        m_path.points.clear();

        m_path.bWasFound = false;
        m_pathIndex      = 0;
        m_flags &= ~InstructorFlags::PathDirty;
        m_goal = {};

        setState(InstructorState::Idle);
        halt();
    }

    InstructorState CInstructor::getState() const
    {
        return m_state;
    }

    String CInstructor::getStateName() const
    {
        return toString(m_state);
    }

    void CInstructor::collectPath(std::vector<Vec3>& outPoints) const
    {
        outPoints.clear();

        if (!m_path.bWasFound || m_path.points.empty())
        {
            return;
        }

        Object* object = host();

        if (!object)
        {
            return;
        }

        const std::size_t start = m_pathIndex < m_path.points.size() ? m_pathIndex : m_path.points.size();

        outPoints.reserve((m_path.points.size() - start) + 1);
        outPoints.push_back(object->getTranslation());

        for (std::size_t index = start; index < m_path.points.size(); ++index)
        {
            const Vec3& point = m_path.points[index];
            const Vec3  delta = point - outPoints.back();

            if (delta.dot(delta) <= 0.0001f)
            {
                continue;
            }

            outPoints.push_back(point);
        }
    }

    std::uint64_t CInstructor::watch(const String& inName, std::function<void(const String&)> inCallback)
    {
        Scene* scene = getScene();

        if (!scene || listenId().isEmpty() || !inCallback)
        {
            return 0;
        }

        const std::uint64_t token = scene->subscribe(listenId(), inName, std::move(inCallback));

        m_watchTokens.push_back(token);

        return token;
    }

    void CInstructor::onTick(float inDeltaTime)
    {
        if (!isActive())
        {
            return;
        }

        m_delta = inDeltaTime;

        ensureEvents();

        if (m_state == InstructorState::Idle)
        {
            halt();

            return;
        }

        m_sinceRepath += inDeltaTime;

        if (!syncGoal())
        {
            if (m_state == InstructorState::Patrol)
            {
                advancePatrol(false);

                return;
            }

            idle();

            return;
        }

        if (!m_goal.actorId.isEmpty() && m_sinceRepath >= REPATH_SECONDS)
        {
            m_flags |= InstructorFlags::PathDirty;
        }

        if (has(m_flags, InstructorFlags::PathDirty) && m_sinceRepath >= REPATH_SECONDS)
        {
            rebuildPath();
        }

        consumePath();

        if (m_path.bWasFound && m_pathIndex >= m_path.points.size())
        {
            if (atGoal())
            {
                if (m_state == InstructorState::Patrol)
                {
                    advancePatrol(true);
                }
                else
                {
                    publish(EVENT_ARRIVED, goalLabel());
                    idle();
                }

                return;
            }

            if (m_sinceRepath >= REPATH_SECONDS)
            {
                rebuildPath();
                consumePath();
            }
        }

        steer();
    }

    Object* CInstructor::host() const
    {
        if (Object* parent = getParent())
        {
            return parent;
        }

        return const_cast<CInstructor*>(this);
    }

    const String& CInstructor::listenId() const
    {
        const String& id = host()->getId();

        if (!id.isEmpty())
        {
            return id;
        }

        return getId();
    }

    void CInstructor::ensureEvents()
    {
        if (!getScene())
        {
            return;
        }

        const String hostId = listenId();
        const String selfId = getId();

        if (sameId(hostId, m_listenedId) && sameId(selfId, m_listenedSelf) && !m_eventTokens.empty())
        {
            return;
        }

        if (hostId.isEmpty() && selfId.isEmpty())
        {
            return;
        }

        clearEvents();
        bind(hostId);

        if (!selfId.isEmpty() && !sameId(selfId, hostId))
        {
            bind(selfId);
        }

        m_listenedId   = hostId;
        m_listenedSelf = selfId;
    }

    void CInstructor::bind(const String& inId)
    {
        if (inId.isEmpty())
        {
            return;
        }

        Scene* scene = getScene();

        if (!scene)
        {
            return;
        }

        const auto listen = [this, scene, inId](const char* inName)
        {
            const String        name = inName;
            const std::uint64_t token =
                scene->subscribe(inId, name, [this, name](const String& inData) { onAddressedEvent(name, inData); });
            m_eventTokens.push_back(token);
        };

        listen(EVENT_MOVE);
        listen(EVENT_PATROL);
        listen(EVENT_IDLE);
        listen(EVENT_STOP);
    }

    void CInstructor::clearEvents()
    {
        if (Scene* scene = getScene())
        {
            for (std::uint64_t token : m_eventTokens)
            {
                scene->unsubscribe(token);
            }
        }

        m_eventTokens.clear();

        m_listenedId   = String::sEmpty();
        m_listenedSelf = String::sEmpty();
    }

    void CInstructor::onAddressedEvent(const String& inName, const String& inData)
    {
        if (inName.equals(EVENT_IDLE) || inName.equals(EVENT_STOP))
        {
            idle();

            return;
        }

        if (inName.equals(EVENT_MOVE))
        {
            const String value = inData.trim();
            Vec3         point = Vec3::sZero();

            if (tryParsePoint(value, point))
            {
                moveTo(point);

                return;
            }

            if (!value.isEmpty())
            {
                moveTo(value);
            }

            return;
        }

        if (!inName.equals(EVENT_PATROL))
        {
            return;
        }

        const String value = inData.trim();

        if (value.isEmpty())
        {
            patrol();

            return;
        }

        Vec3 point = Vec3::sZero();

        if (tryParsePoint(value, point))
        {
            clearWaypoints();
            addWaypoint(point);
            patrol();

            return;
        }

        clearWaypoints();

        for (const String& token : value.split(','))
        {
            const String id = token.trim();

            if (!id.isEmpty())
            {
                addWaypoint(id);
            }
        }

        patrol();
    }

    void CInstructor::publish(const String& inName, const String& inData) const
    {
        Scene* scene = getScene();

        if (!scene)
        {
            return;
        }

        const String hostId = listenId();

        if (!hostId.isEmpty())
        {
            scene->sendTo(hostId, inName, inData);
        }

        if (!getId().isEmpty() && !sameId(getId(), hostId))
        {
            scene->sendTo(getId(), inName, inData);
        }
    }

    void CInstructor::setState(InstructorState inState)
    {
        if (m_state == inState)
        {
            return;
        }

        m_state = inState;

        publish(EVENT_STATE, toString(inState));
    }

    bool CInstructor::resolveMark(const InstructorMark& inMark, Vec3& outPoint) const
    {
        if (inMark.actorId.isEmpty())
        {
            outPoint = inMark.point;

            return true;
        }

        const Scene* scene = getScene();

        if (!scene)
        {
            return false;
        }

        const Actor* actor = scene->getActor(inMark.actorId);

        if (!actor || actor == host())
        {
            return false;
        }

        outPoint = actor->getTranslation();

        return true;
    }

    bool CInstructor::syncGoal()
    {
        Vec3 point = Vec3::sZero();

        if (!resolveMark(m_goal, point))
        {
            return false;
        }

        const float moved = flatDistance(m_goal.point, point);
        m_goal.point      = point;

        if (moved > m_cellSize)
        {
            m_flags |= InstructorFlags::PathDirty;
            m_sinceRepath = REPATH_SECONDS;
        }

        return true;
    }

    void CInstructor::rebuildPath()
    {
        m_sinceRepath = 0.0f;
        m_pathIndex   = 0;

        m_path.points.clear();

        m_path.bWasFound = false;

        Scene* scene = getScene();

        if (!scene)
        {
            m_flags |= InstructorFlags::PathDirty;

            return;
        }

        Navigation::Query query;
        query.from            = host()->getTranslation();
        query.to              = m_goal.point;
        query.cellSize        = m_cellSize;
        query.agentRadius     = m_agentRadius;
        query.agentHalfHeight = halfHeight();
        query.ignored         = host();

        m_path = Navigation::find(*scene, query);
        ((!m_path.bWasFound) ? (m_flags |= InstructorFlags::PathDirty) : (m_flags &= ~InstructorFlags::PathDirty));
    }

    void CInstructor::consumePath()
    {
        const Vec3 position = host()->getTranslation();
        while (m_path.bWasFound && m_pathIndex < m_path.points.size())
        {
            if (flatDistance(position, m_path.points[m_pathIndex]) > m_acceptance)
            {
                return;
            }

            ++m_pathIndex;
        }
    }

    void CInstructor::steer()
    {
        if (!m_path.bWasFound || m_pathIndex >= m_path.points.size())
        {
            halt();

            return;
        }

        const Vec3  position = host()->getTranslation();
        const Vec3& target   = m_path.points[m_pathIndex];

        if (flatDistance(position, target) <= 0.001f)
        {
            halt();

            return;
        }

        drive(Vec3(target.x - position.x, target.y - position.y, 0.0f));
    }

    void CInstructor::halt()
    {
        drive(Vec3::sZero());
    }

    void CInstructor::drive(const Vec3& inDirection)
    {
        Object*    object  = host();
        const bool bMoving = flatDistance(Vec3::sZero(), inDirection) > 0.001f;

        if (!bMoving || m_delta <= 0.0f)
        {
            return;
        }

        const Vec3 flat(inDirection.x, inDirection.y, 0.0f);
        Vec3       look = object->getTranslation();
        look.x += flat.x;
        look.y += flat.y;
        object->lookAt(look);

        const float speed = m_moveScale / MOVE_STEP;

        object->addAbsoluteTranslation(flat.normalize() * speed * m_delta);
    }

    void CInstructor::advancePatrol(bool bInHasArrived)
    {
        if (bInHasArrived)
        {
            publish(EVENT_ARRIVED, goalLabel());
        }

        if (m_waypoints.empty())
        {
            idle();

            return;
        }

        const std::size_t count = m_waypoints.size();

        for (std::size_t hop = 0; hop < count; ++hop)
        {
            const std::size_t index = (m_waypointIndex + 1 + hop) % count;
            Vec3              point = Vec3::sZero();

            if (!resolveMark(m_waypoints[index], point))
            {
                continue;
            }

            if (flatDistance(host()->getTranslation(), point) <= m_acceptance)
            {
                continue;
            }

            m_waypointIndex = index;
            m_goal          = m_waypoints[index];
            m_goal.point    = point;
            m_flags |= InstructorFlags::PathDirty;
            m_sinceRepath = REPATH_SECONDS;
            m_pathIndex   = 0;

            return;
        }

        idle();
    }

    bool CInstructor::claimWaypoint(std::size_t inIndex)
    {
        if (inIndex >= m_waypoints.size())
        {
            return false;
        }

        Vec3 point = Vec3::sZero();

        if (!resolveMark(m_waypoints[inIndex], point))
        {
            return false;
        }

        m_waypointIndex = inIndex;
        m_goal          = m_waypoints[inIndex];
        m_goal.point    = point;
        m_flags |= InstructorFlags::PathDirty;
        m_sinceRepath = REPATH_SECONDS;
        m_pathIndex   = 0;

        return true;
    }

    bool CInstructor::atGoal() const
    {
        return flatDistance(host()->getTranslation(), m_goal.point) <= m_acceptance;
    }

    float CInstructor::halfHeight() const
    {
        const Bounds3D& bounds = host()->getBounds();

        if (bounds.isEmpty())
        {
            return 1.0f;
        }

        return std::max(0.5f, bounds.getSize().z * 0.5f);
    }

    String CInstructor::goalLabel() const
    {
        if (!m_goal.actorId.isEmpty())
        {
            return m_goal.actorId;
        }

        return m_goal.point.toString();
    }
}
