#include "CharacterAnimDriver.h"

namespace eage::anim
{
    void CharacterAnimDriver::Resolve()
    {
        m_idle = m_anim.FindState(m_n.idle);         m_loco = m_anim.FindState(m_n.locomotion);
        m_cIdle = m_anim.FindState(m_n.crouchIdle);  m_cMove = m_anim.FindState(m_n.crouchMove);
        m_jump = m_anim.FindState(m_n.jump);         m_fall = m_anim.FindState(m_n.fall);
        m_land = m_anim.FindState(m_n.land);
    }

    void CharacterAnimDriver::Update(const physics::CharacterState& s)
    {
        const float speed = math::Length(math::Horizontal(s.velocity));
        m_anim.SetParameter(speed);
        const bool moving = speed > 0.15f;

        if (!s.grounded)
        {
            if (s.velocity.y > 0.5f && m_jump >= 0) Go(m_jump, 0.08f);
            else if (m_fall >= 0 && s.velocity.y < -0.5f) Go(m_fall, 0.15f);
            return;
        }
        if (s.justLanded && m_land >= 0 && s.landingSpeed > 3.0f) { Go(m_land, 0.05f); return; }
        // trwa animacja lądowania: nie przerywaj, dopóki się nie skończy
        if (m_anim.CurrentState() == m_land && m_land >= 0 && !m_anim.IsFinished()) return;

        if (s.crouched) Go(moving ? (m_cMove >= 0 ? m_cMove : m_loco) : (m_cIdle >= 0 ? m_cIdle : m_idle), 0.2f);
        else            Go(moving ? m_loco : m_idle, 0.2f);
    }
}
