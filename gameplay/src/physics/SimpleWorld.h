#pragma once
// Referencyjny backend fizyki: świat złożony z AABB, wyłącznie CPU, bez zależności.
// Służy do testów logiki oraz jako fallback. Kapsuły są zawsze pionowe, więc zapytania
// kapsuła-AABB są DOKŁADNE (nie przybliżone). Sweep: conservative advancement (funkcja odległości
// jest wypukła wzdłuż ruchu, więc krok gap/closing nigdy nie przeskakuje kontaktu).
#include "PhysicsWorld.h"
#include <vector>

namespace eage::physics
{
    class SimpleWorld final : public IPhysicsWorld
    {
    public:
        float gravity = 9.81f;

        BodyId AddStaticBox(const Vec3& center, const Vec3& halfExtents, uint32_t layer = LayerStatic) override;
        BodyId AddDynamicBox(const Vec3& center, const Vec3& halfExtents, float mass, uint32_t layer = LayerItem) override;
        void   RemoveBody(BodyId id) override;
        void   SetEnabled(BodyId id, bool enabled) override;
        void   SetBoxShape(BodyId id, const Vec3& center, const Vec3& halfExtents) override;
        bool   GetBodyPose(BodyId id, Vec3& center, Quat& rotation) const override;
        void   SetUserData(BodyId id, uint64_t data) override;
        uint64_t GetUserData(BodyId id) const override;
        void   Step(float fixedDt) override;

        RayHit   Raycast(const Vec3& from, const Vec3& to, uint32_t mask = LayerAll) const override;
        SweepHit SweepCapsule(const Vec3& from, const Vec3& to, float radius, float halfSegment, uint32_t mask = kWorldMask) const override;
        Vec3     ComputePenetration(const Vec3& center, float radius, float halfSegment, uint32_t mask = kWorldMask) const override;

        size_t BodyCount() const { return m_aliveCount; }

    private:
        struct Body
        {
            Vec3     c, h, vel{};
            uint32_t layer = LayerStatic;
            uint64_t user  = 0;
            bool     enabled = true, alive = false, dynamic = false;
        };
        Body*       Get(BodyId id)       { return (id > 0 && id <= m_bodies.size() && m_bodies[id - 1].alive) ? &m_bodies[id - 1] : nullptr; }
        const Body* Get(BodyId id) const { return (id > 0 && id <= m_bodies.size() && m_bodies[id - 1].alive) ? &m_bodies[id - 1] : nullptr; }
        BodyId Add(const Body& b);

        std::vector<Body> m_bodies; // id = indeks + 1; sloty usuniętych bywają ponownie używane
        std::vector<uint32_t> m_free;
        size_t m_aliveCount = 0;
    };
}
