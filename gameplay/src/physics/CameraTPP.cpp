#include "CameraTPP.h"
#include <cmath>

namespace eage::physics
{
    using namespace math;

    void CameraTPP::AddLook(float dYaw, float dPitch)
    {
        m_view.yaw += dYaw;
        const float twoPi = 2.0f * kPi;
        if (m_view.yaw > kPi) m_view.yaw -= twoPi;
        if (m_view.yaw < -kPi) m_view.yaw += twoPi;
        m_view.pitch = Clamp(m_view.pitch + dPitch, m_p.minPitchDeg * kDeg2Rad, m_p.maxPitchDeg * kDeg2Rad);
    }

    void CameraTPP::Zoom(float delta)
    {
        m_p.distance = Clamp(m_p.distance + delta, m_p.minDistance, m_p.maxDistance);
    }

    void CameraTPP::Update(const IPhysicsWorld& world, const Vec3& feet, float dt)
    {
        const float cy = std::cos(m_view.yaw), sy = std::sin(m_view.yaw);
        const float cp = std::cos(m_view.pitch), sp = std::sin(m_view.pitch);
        // forward: pitch > 0 = w dół
        const Vec3 fwd{ sy * cp, -sp, cy * cp };
        const Vec3 right{ cy, 0.0f, -sy };

        // Pivot: nad stopami, z przesunięciem barkowym. Najpierw sprawdź, czy przesunięcie barkowe nie wchodzi w ścianę.
        const Vec3 basePivot = feet + Vec3{ 0, m_p.pivotHeight, 0 };
        Vec3 pivot = basePivot;
        if (std::fabs(m_p.shoulderX) > 1e-4f)
        {
            const SweepHit sh = world.SweepCapsule(basePivot, basePivot + right * m_p.shoulderX, m_p.probeRadius * 0.6f, 0.0f, m_p.mask);
            pivot = basePivot + right * (m_p.shoulderX * (sh.hit ? sh.fraction : 1.0f));
        }

        // Sweep kuli od pivotu do pożądanej pozycji
        const float desired = m_p.distance;
        const Vec3 wanted = pivot - fwd * desired;
        float allowed = desired;
        m_view.obstructed = false;
        const SweepHit h = world.SweepCapsule(pivot, wanted, m_p.probeRadius, 0.0f, m_p.mask);
        if (h.hit)
        {
            allowed = desired * h.fraction;
            m_view.obstructed = true;
        }
        allowed = std::max(allowed, 0.0f);

        // Zbliżanie natychmiast (nigdy nie pokazuj wnętrza ściany), oddalanie płynnie.
        if (m_first || allowed < m_view.currentDistance)
            m_view.currentDistance = allowed;
        else
            m_view.currentDistance = std::min(allowed, m_view.currentDistance + (allowed - m_view.currentDistance) * (1.0f - std::exp(-m_p.recoverSpeed * dt)));
        m_first = false;

        m_view.target = pivot;
        m_view.forward = fwd;
        m_view.position = pivot - fwd * m_view.currentDistance;
    }
}
