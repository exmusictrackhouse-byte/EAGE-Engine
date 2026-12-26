#include "BulletWorld.h"
#include <btBulletDynamicsCommon.h>
#include <algorithm>
#include <cmath>

namespace eage::physics
{
    namespace
    {
        inline btVector3 ToBt(const Vec3& v) { return btVector3(v.x, v.y, v.z); }
        inline Vec3 FromBt(const btVector3& v) { return Vec3{ v.x(), v.y(), v.z() }; }
    }

    struct BulletWorld::Impl
    {
        struct Body
        {
            std::unique_ptr<btCollisionShape> shape;
            std::unique_ptr<btDefaultMotionState> motion;
            std::unique_ptr<btRigidBody> body;
            uint32_t layer = 0;
            uint64_t user = 0;
            bool inWorld = false, dynamic = false;
        };
        struct CapsuleKey { float r, hs; };

        btDefaultCollisionConfiguration cfg;
        btCollisionDispatcher dispatcher{ &cfg };
        btDbvtBroadphase broadphase;
        btSequentialImpulseConstraintSolver solver;
        btDiscreteDynamicsWorld world{ &dispatcher, &broadphase, &solver, &cfg };

        std::vector<Body> bodies;                 // BodyId = indeks + 1
        std::vector<uint32_t> freeSlots;
        mutable std::vector<std::pair<CapsuleKey, std::unique_ptr<btCapsuleShape>>> capsuleCache;

        Body* Get(BodyId id) { return (id > 0 && id <= bodies.size() && bodies[id - 1].body) ? &bodies[id - 1] : nullptr; }
        const Body* Get(BodyId id) const { return (id > 0 && id <= bodies.size() && bodies[id - 1].body) ? &bodies[id - 1] : nullptr; }

        BodyId AddBox(const Vec3& c, const Vec3& h, float mass, uint32_t layer)
        {
            Body b;
            b.shape = std::make_unique<btBoxShape>(ToBt(h));
            btTransform t; t.setIdentity(); t.setOrigin(ToBt(c));
            b.motion = std::make_unique<btDefaultMotionState>(t);
            btVector3 inertia(0, 0, 0);
            if (mass > 0.0f) b.shape->calculateLocalInertia(mass, inertia);
            btRigidBody::btRigidBodyConstructionInfo ci(mass, b.motion.get(), b.shape.get(), inertia);
            b.body = std::make_unique<btRigidBody>(ci);
            b.layer = layer; b.dynamic = mass > 0.0f;
            // statyczne i kinematyczne nie reagują na siły; dynamiczne tak
            world.addRigidBody(b.body.get(), static_cast<int>(layer), static_cast<int>(LayerAll));
            b.inWorld = true;

            BodyId id;
            if (!freeSlots.empty()) { const uint32_t s = freeSlots.back(); freeSlots.pop_back(); bodies[s] = std::move(b); id = s + 1; }
            else { bodies.push_back(std::move(b)); id = static_cast<BodyId>(bodies.size()); }
            bodies[id - 1].body->setUserIndex(static_cast<int>(id));
            return id;
        }

        btCapsuleShape* Capsule(float r, float hs) const
        {
            for (auto& e : capsuleCache)
                if (std::fabs(e.first.r - r) < 1e-5f && std::fabs(e.first.hs - hs) < 1e-5f) return e.second.get();
            capsuleCache.emplace_back(CapsuleKey{ r, hs }, std::make_unique<btCapsuleShape>(r, 2.0f * hs)); // btCapsuleShape(radius, wysokość walca), oś Y
            return capsuleCache.back().second.get();
        }
    };

    BulletWorld::BulletWorld() : m_impl(std::make_unique<Impl>())
    {
        m_impl->world.setGravity(btVector3(0, -9.81f, 0));
    }
    BulletWorld::~BulletWorld()
    {
        for (auto& b : m_impl->bodies)
            if (b.body && b.inWorld) m_impl->world.removeRigidBody(b.body.get());
    }
    void BulletWorld::SetGravity(float g) { m_impl->world.setGravity(btVector3(0, -g, 0)); }

    BodyId BulletWorld::AddStaticBox(const Vec3& c, const Vec3& h, uint32_t layer) { return m_impl->AddBox(c, h, 0.0f, layer); }
    BodyId BulletWorld::AddDynamicBox(const Vec3& c, const Vec3& h, float mass, uint32_t layer) { return m_impl->AddBox(c, h, std::max(mass, 0.01f), layer); }

    void BulletWorld::RemoveBody(BodyId id)
    {
        auto* b = m_impl->Get(id);
        if (!b) return;
        if (b->inWorld) m_impl->world.removeRigidBody(b->body.get());
        *b = Impl::Body{};
        m_impl->freeSlots.push_back(id - 1);
    }

    void BulletWorld::SetEnabled(BodyId id, bool enabled)
    {
        auto* b = m_impl->Get(id);
        if (!b || b->inWorld == enabled) return;
        if (enabled) m_impl->world.addRigidBody(b->body.get(), static_cast<int>(b->layer), static_cast<int>(LayerAll));
        else m_impl->world.removeRigidBody(b->body.get());
        b->inWorld = enabled;
    }

    void BulletWorld::SetBoxShape(BodyId id, const Vec3& c, const Vec3& h)
    {
        auto* b = m_impl->Get(id);
        if (!b) return;
        const bool wasIn = b->inWorld;
        if (wasIn) m_impl->world.removeRigidBody(b->body.get());
        b->shape = std::make_unique<btBoxShape>(ToBt(h));   // stary kształt zwalniany dopiero po odpięciu ciała
        b->body->setCollisionShape(b->shape.get());
        btTransform t; t.setIdentity(); t.setOrigin(ToBt(c));
        b->body->setWorldTransform(t);
        if (b->motion) b->motion->setWorldTransform(t);
        if (wasIn) m_impl->world.addRigidBody(b->body.get(), static_cast<int>(b->layer), static_cast<int>(LayerAll));
    }

    bool BulletWorld::GetBodyPose(BodyId id, Vec3& c, Quat& r) const
    {
        const auto* b = m_impl->Get(id);
        if (!b) return false;
        btTransform t;
        b->motion->getWorldTransform(t);
        c = FromBt(t.getOrigin());
        const btQuaternion q = t.getRotation();
        r = Quat{ q.x(), q.y(), q.z(), q.w() };
        return true;
    }

    void BulletWorld::SetUserData(BodyId id, uint64_t d) { if (auto* b = m_impl->Get(id)) b->user = d; }
    uint64_t BulletWorld::GetUserData(BodyId id) const { const auto* b = m_impl->Get(id); return b ? b->user : 0; }

    void BulletWorld::Step(float dt)
    {
        // Dokładnie jeden podkrok o stałej długości dt (krok stały zapewnia FixedStepper po stronie gry).
        m_impl->world.stepSimulation(dt, 1, dt);
    }

    RayHit BulletWorld::Raycast(const Vec3& from, const Vec3& to, uint32_t mask) const
    {
        RayHit out;
        const btVector3 f = ToBt(from), t = ToBt(to);
        btCollisionWorld::ClosestRayResultCallback cb(f, t);
        cb.m_collisionFilterGroup = static_cast<int>(LayerAll);
        cb.m_collisionFilterMask = static_cast<int>(mask);
        m_impl->world.rayTest(f, t, cb);
        if (cb.hasHit())
        {
            out.hit = true;
            out.fraction = cb.m_closestHitFraction;
            out.point = FromBt(cb.m_hitPointWorld);
            out.normal = FromBt(cb.m_hitNormalWorld.normalized());
            out.body = static_cast<BodyId>(cb.m_collisionObject->getUserIndex());
        }
        return out;
    }

    namespace
    {
        // Ignoruje kontakty, w których ruch oddala się od powierzchni lub jest do niej równoległy
        // (kapsuła stykająca się z podłogą/ścianą nie ma "zahaczać" o nią przy ruchu wzdłuż).
        struct SweepCallback : btCollisionWorld::ClosestConvexResultCallback
        {
            btVector3 dir;
            SweepCallback(const btVector3& from, const btVector3& to, const btVector3& d)
                : btCollisionWorld::ClosestConvexResultCallback(from, to), dir(d) {}
            btScalar addSingleResult(btCollisionWorld::LocalConvexResult& r, bool normalInWorldSpace) override
            {
                btVector3 n = normalInWorldSpace ? r.m_hitNormalLocal
                                                 : r.m_hitCollisionObject->getWorldTransform().getBasis() * r.m_hitNormalLocal;
                if (n.dot(dir) >= -1e-4f) return 1.0f;
                return btCollisionWorld::ClosestConvexResultCallback::addSingleResult(r, normalInWorldSpace);
            }
        };
    }

    SweepHit BulletWorld::SweepCapsule(const Vec3& from, const Vec3& to, float radius, float hs, uint32_t mask) const
    {
        SweepHit out;
        const Vec3 d = to - from;
        const float len = math::Length(d);
        if (len < 1e-7f) return out;
        btTransform tf, tt; tf.setIdentity(); tt.setIdentity();
        tf.setOrigin(ToBt(from)); tt.setOrigin(ToBt(to));
        SweepCallback cb(tf.getOrigin(), tt.getOrigin(), ToBt(d / len));
        cb.m_collisionFilterGroup = static_cast<int>(LayerAll);
        cb.m_collisionFilterMask = static_cast<int>(mask);
        m_impl->world.convexSweepTest(m_impl->Capsule(radius, hs), tf, tt, cb, 0.0f);
        if (cb.hasHit())
        {
            out.hit = true;
            out.fraction = cb.m_closestHitFraction;
            out.normal = FromBt(cb.m_hitNormalWorld.normalized());
            out.point = FromBt(cb.m_hitPointWorld);
            out.body = static_cast<BodyId>(cb.m_hitCollisionObject->getUserIndex());
        }
        return out;
    }

    Vec3 BulletWorld::ComputePenetration(const Vec3& center, float radius, float hs, uint32_t mask) const
    {
        struct Cb : btCollisionWorld::ContactResultCallback
        {
            const btCollisionObject* self = nullptr;
            btVector3 best{ 0, 0, 0 }; float bestDepth = 0.0f;
            btScalar addSingleResult(btManifoldPoint& cp, const btCollisionObjectWrapper* a, int, int,
                                     const btCollisionObjectWrapper*, int, int) override
            {
                const float depth = -cp.getDistance();   // distance < 0 => penetracja
                if (depth > bestDepth)
                {
                    bestDepth = depth;
                    // m_normalWorldOnB wskazuje od B ku A. Jeśli nasz obiekt to A: wypchnij wzdłuż normalnej, w przeciwnym razie odwrotnie.
                    best = (a->getCollisionObject() == self ? cp.m_normalWorldOnB : -cp.m_normalWorldOnB) * depth;
                }
                return 0.0f;
            }
        };
        btCollisionObject probe;
        probe.setCollisionShape(m_impl->Capsule(radius, hs));
        btTransform t; t.setIdentity(); t.setOrigin(ToBt(center));
        probe.setWorldTransform(t);
        Cb cb; cb.self = &probe;
        cb.m_collisionFilterGroup = static_cast<int>(LayerAll);
        cb.m_collisionFilterMask = static_cast<int>(mask);
        m_impl->world.contactTest(&probe, cb);
        return FromBt(cb.best);
    }
}
