#pragma once
// Backend Bullet Physics (3.x) dla IPhysicsWorld.
// !!! STATUS: napisany pod API Bullet 3.x, NIE SKOMPILOWANY ani nieprzetestowany w środowisku, w którym powstał
// (brak Bulleta i sieci). Pierwsza kompilacja na Windows może wymagać drobnych poprawek - patrz docs/INTEGRATION.md.
// Cała reszta modułu działa na IPhysicsWorld, więc jest testowana na SimpleWorld.
#include "PhysicsWorld.h"
#include <memory>
#include <unordered_map>
#include <vector>

class btCollisionShape;
class btRigidBody;
class btDiscreteDynamicsWorld;
class btCapsuleShape;

namespace eage::physics
{
    class BulletWorld final : public IPhysicsWorld
    {
    public:
        BulletWorld();
        ~BulletWorld() override;
        BulletWorld(const BulletWorld&) = delete;
        BulletWorld& operator=(const BulletWorld&) = delete;

        void SetGravity(float g);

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
        SweepHit SweepCapsule(const Vec3& from, const Vec3& to, float radius, float halfSegment,
                              uint32_t mask = kWorldMask) const override;
        Vec3     ComputePenetration(const Vec3& center, float radius, float halfSegment,
                                    uint32_t mask = kWorldMask) const override;

    private:
        struct Impl;
        std::unique_ptr<Impl> m_impl;
    };
}
