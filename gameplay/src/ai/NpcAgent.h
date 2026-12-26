#pragma once
// Agent NPC: podąża ścieżką z NavGrid, poruszany tym samym kontrolerem co gracz (schody, kolizje, grawitacja).
#include "../physics/CharacterController.h"
#include "NavGrid.h"

namespace eage::ai
{
    class NpcAgent
    {
    public:
        enum class Status { Idle, Moving, Arrived, NoPath, Stuck };

        NpcAgent(IPhysicsWorld& world, NavGrid& nav, const physics::CharacterParams& params, const Vec3& feet);

        void SetTarget(const Vec3& target);   // wylicza ścieżkę natychmiast
        void Stop();
        void Update(float dt);                // co tick fizyki (po odświeżeniu świata)

        Status GetStatus() const { return m_status; }
        const physics::CharacterController& Controller() const { return m_ctrl; }
        physics::CharacterController& Controller() { return m_ctrl; }
        float Yaw() const { return m_yaw; }
        const std::vector<Vec3>& Path() const { return m_path; }

        bool  runWhenFar = true;          // bieg, gdy cel jest dalej niż runDistance
        float runDistance = 8.0f;
        float arriveRadius = 0.25f;
        float repathInterval = 0.75f;     // okresowe przeliczanie (drzwi, ruchomy cel)

    private:
        bool Repath();
        IPhysicsWorld& m_world;
        NavGrid& m_nav;
        physics::CharacterController m_ctrl;
        std::vector<Vec3> m_path;
        size_t m_wp = 0;
        Vec3 m_target{};
        Status m_status = Status::Idle;
        float m_yaw = 0.0f, m_repathTimer = 0.0f, m_stuckTimer = 0.0f;
        Vec3 m_stuckRef{};
        int m_stuckCount = 0;
    };
}
