#include "NpcAgent.h"
#include <cmath>

namespace eage::ai
{
    using namespace math;

    NpcAgent::NpcAgent(IPhysicsWorld& w, NavGrid& n, const physics::CharacterParams& p, const Vec3& feet)
        : m_world(w), m_nav(n), m_ctrl(w, p, feet) {}

    bool NpcAgent::Repath()
    {
        std::vector<Vec3> p;
        if (!m_nav.FindPath(m_world, m_ctrl.State().position, m_target, p)) return false;
        m_path = std::move(p);
        m_wp = 0;
        return true;
    }

    void NpcAgent::SetTarget(const Vec3& t)
    {
        m_target = t;
        m_stuckCount = 0;
        m_repathTimer = 0.0f;
        m_stuckTimer = 0.0f;
        m_stuckRef = m_ctrl.State().position;
        if (Repath()) m_status = Status::Moving;
        else { m_path.clear(); m_status = Status::NoPath; }
    }

    void NpcAgent::Stop() { m_path.clear(); m_status = Status::Idle; }

    void NpcAgent::Update(float dt)
    {
        physics::CharacterInput in;
        if (m_status == Status::Moving)
        {
            m_repathTimer += dt;
            m_stuckTimer += dt;
            const Vec3 pos = m_ctrl.State().position;

            if (m_repathTimer >= repathInterval)
            {
                m_repathTimer = 0.0f;
                if (!Repath()) { m_status = Status::NoPath; m_path.clear(); }
            }
            if (m_status == Status::Moving && m_stuckTimer >= 1.0f)
            {
                if (Length(Horizontal(pos - m_stuckRef)) < 0.15f)
                {
                    if (++m_stuckCount >= 3) m_status = Status::Stuck;
                    else if (!Repath()) m_status = Status::NoPath;
                }
                else m_stuckCount = 0;
                m_stuckTimer = 0.0f;
                m_stuckRef = pos;
            }

            if (m_status == Status::Moving)
            {
                // pomiń osiągnięte punkty (w poziomie; stopień wysokości rozwiązuje kontroler)
                while (m_wp < m_path.size() && Length(Horizontal(m_path[m_wp] - pos)) < arriveRadius) ++m_wp;
                if (m_wp >= m_path.size())
                {
                    m_status = Status::Arrived;
                }
                else
                {
                    const Vec3 d = Horizontal(m_path[m_wp] - pos);
                    const Vec3 dir = Normalize(d);
                    in.moveDirWorld = dir;
                    in.run = runWhenFar && Length(Horizontal(m_target - pos)) > runDistance;
                    const float want = std::atan2(dir.x, dir.z);
                    float diff = want - m_yaw;
                    while (diff > kPi) diff -= 2 * kPi;
                    while (diff < -kPi) diff += 2 * kPi;
                    m_yaw += Clamp(diff, -8.0f * dt, 8.0f * dt); // max ~460 st/s
                }
            }
        }
        m_ctrl.Update(in, dt);
    }
}
