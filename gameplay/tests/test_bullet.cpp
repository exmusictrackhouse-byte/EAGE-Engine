// Testy zgodności backendu Bullet z kontraktem IPhysicsWorld (te same scenariusze co dla SimpleWorld).
// !!! NIE URUCHOMIONE w środowisku autora (brak Bullet). To pierwszy test, który trzeba odpalić na Windows.
#include "TestFramework.h"
#include "../src/physics/BulletWorld.h"
#include "../src/physics/CameraTPP.h"
#include "../src/physics/CharacterController.h"

using namespace eage::physics;
using namespace eage::math;

namespace
{
    constexpr float kDt = 1.0f / 60.0f;
    void AddFloor(IPhysicsWorld& w) { w.AddStaticBox({ 0, -0.5f, 0 }, { 20, 0.5f, 20 }); }
    CharacterInput Fwd(bool run = false) { CharacterInput i; i.moveDirWorld = { 0, 0, 1 }; i.run = run; return i; }
}

TEST(Bullet_RaycastAndSweep)
{
    BulletWorld w;
    w.AddStaticBox({ 0, 1, 5 }, { 5, 1, 0.5f });
    const RayHit r = w.Raycast({ 0, 1, 0 }, { 0, 1, 10 });
    CHECK(r.hit);
    CHECK_NEAR(r.fraction * 10.0f, 4.5f, 0.01f);
    const SweepHit s = w.SweepCapsule({ 0, 0.9f, 0 }, { 0, 0.9f, 10 }, 0.3f, 0.6f);
    CHECK(s.hit);
    CHECK_NEAR(s.fraction * 10.0f, 4.2f, 0.05f);
    CHECK(!w.SweepCapsule({ 0, 0.9f, 0 }, { 0, 0.9f, 3 }, 0.3f, 0.6f).hit);
}

TEST(Bullet_Penetration)
{
    BulletWorld w;
    w.AddStaticBox({ 0, 0, 0 }, { 1, 1, 1 });
    const Vec3 pen = w.ComputePenetration({ 1.2f, 0.0f, 0.0f }, 0.3f, 0.2f);   // 0.1 w głąb od strony +X
    CHECK(pen.x > 0.05f);                                                       // wypchnięcie w +X
    CHECK(LengthSq(w.ComputePenetration({ 3.0f, 0, 0 }, 0.3f, 0.2f)) < 1e-8f);
}

TEST(Bullet_CharacterStandsAndBlocked)
{
    BulletWorld w; AddFloor(w);
    w.AddStaticBox({ 0, 1.5f, 5 }, { 10, 1.5f, 0.1f });
    CharacterController c(w, {}, { 0, 0.5f, 0 });
    for (int i = 0; i < 120; ++i) c.Update({}, kDt);
    CHECK(c.State().grounded);
    CHECK_NEAR(c.State().position.y, 0.0f, 0.01f);
    float maxZ = 0;
    for (int i = 0; i < 600; ++i) { c.Update(Fwd(true), kDt); maxZ = std::max(maxZ, c.State().position.z); }
    CHECK(maxZ <= 4.9f - 0.3f + 0.01f);
}

TEST(Bullet_Stairs)
{
    BulletWorld w; AddFloor(w);
    for (int i = 0; i < 10; ++i)
    {
        const float top = (i + 1) * 0.2f;
        w.AddStaticBox({ 0, top * 0.5f, 2.0f + 0.4f * i + 0.2f }, { 2.0f, top * 0.5f, 0.2f });
    }
    w.AddStaticBox({ 0, 1.0f, 8.0f }, { 2.0f, 1.0f, 2.0f });
    CharacterController c(w, {}, { 0, 0, 0 });
    for (int i = 0; i < 96; ++i) c.Update(Fwd(true), kDt);
    CHECK(c.State().position.z > 6.0f);
    CHECK_NEAR(c.State().position.y, 2.0f, 0.02f);
}

TEST(Bullet_DynamicBoxRests)
{
    BulletWorld w; AddFloor(w);
    const BodyId b = w.AddDynamicBox({ 0, 3.0f, 0 }, { 0.25f, 0.25f, 0.25f }, 2.0f);
    for (int i = 0; i < 300; ++i) w.Step(kDt);
    Vec3 c; Quat q;
    CHECK(w.GetBodyPose(b, c, q));
    CHECK_NEAR(c.y, 0.25f, 0.02f);
}

TEST(Bullet_Camera)
{
    BulletWorld w; AddFloor(w);
    w.AddStaticBox({ 0, 2, -1.2f }, { 10, 2, 0.1f });
    CameraTPP cam;
    cam.Update(w, { 0, 0, 0 }, kDt);
    CHECK(cam.View().obstructed);
    CHECK(cam.View().position.z >= -1.1f + 0.25f - 0.02f);
}
