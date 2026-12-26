#include "TestFramework.h"
#include "../src/physics/CameraTPP.h"
#include "../src/physics/CharacterController.h"
#include "../src/physics/SimpleWorld.h"

using namespace eage::physics;
using namespace eage::math;

namespace
{
    constexpr float kDt = 1.0f / 60.0f;

    // Podłoga 40x40 m, wierzch na y=0.
    void AddFloor(SimpleWorld& w) { w.AddStaticBox({ 0, -0.5f, 0 }, { 20, 0.5f, 20 }); }

    void Run(CharacterController& c, const CharacterInput& in, float seconds)
    {
        const int n = static_cast<int>(seconds / kDt + 0.5f);
        for (int i = 0; i < n; ++i) c.Update(in, kDt);
    }
    CharacterInput Forward(bool run = false) { CharacterInput i; i.moveDirWorld = { 0, 0, 1 }; i.run = run; return i; }
}

TEST(Sweep_ExactAgainstBox)
{
    SimpleWorld w;
    w.AddStaticBox({ 0, 1, 5 }, { 5, 1, 0.5f }); // ściana: z od 4.5 do 5.5
    const SweepHit h = w.SweepCapsule({ 0, 0.9f, 0 }, { 0, 0.9f, 10 }, 0.3f, 0.6f);
    CHECK(h.hit);
    CHECK_NEAR(h.fraction * 10.0f, 4.2f, 0.01f);
    CHECK_NEAR(h.normal.z, -1.0f, 1e-3f);
    const SweepHit miss = w.SweepCapsule({ 0, 0.9f, 0 }, { 0, 0.9f, 3 }, 0.3f, 0.6f);
    CHECK(!miss.hit);
}

TEST(Raycast_Basic)
{
    SimpleWorld w;
    w.AddStaticBox({ 0, 0, 5 }, { 1, 1, 1 });
    const RayHit r = w.Raycast({ 0, 0, 0 }, { 0, 0, 10 });
    CHECK(r.hit);
    CHECK_NEAR(r.fraction * 10.0f, 4.0f, 1e-3f);
    CHECK_NEAR(r.normal.z, -1.0f, 1e-3f);
    CHECK(!w.Raycast({ 5, 0, 0 }, { 5, 0, 10 }).hit);
}

TEST(Character_StandsOnFloor)
{
    SimpleWorld w; AddFloor(w);
    CharacterController c(w, {}, { 0, 0.5f, 0 }); // start 0.5 m nad podłogą
    Run(c, {}, 2.0f);
    CHECK(c.State().grounded);
    CHECK_NEAR(c.State().position.y, 0.0f, 0.002f);
    CHECK_NEAR(c.State().velocity.y, 0.0f, 1e-3f);
}

TEST(Character_LandsFromHeight)
{
    SimpleWorld w; AddFloor(w);
    CharacterController c(w, {}, { 0, 3.0f, 0 });
    bool landed = false;
    for (int i = 0; i < 300; ++i) { c.Update({}, kDt); landed |= c.State().justLanded; }
    CHECK(landed);
    CHECK(c.State().grounded);
    CHECK_NEAR(c.State().position.y, 0.0f, 0.002f);
}

TEST(Character_WalkSpeedsAreCorrect)
{
    SimpleWorld w; AddFloor(w);
    CharacterParams p;
    {
        CharacterController c(w, p, { 0, 0, -15 });
        Run(c, Forward(false), 1.0f);
        CHECK_NEAR(c.HorizontalSpeed(), p.walkSpeed, 0.01f);
    }
    {
        CharacterController c(w, p, { 0, 0, -15 });
        Run(c, Forward(true), 1.0f);
        CHECK_NEAR(c.HorizontalSpeed(), p.runSpeed, 0.01f);
    }
    {
        CharacterInput in = Forward(true); in.crouchHeld = true;
        CharacterController c(w, p, { 0, 0, -15 });
        Run(c, in, 1.0f);
        CHECK_NEAR(c.HorizontalSpeed(), p.crouchSpeed, 0.01f);
        CHECK(c.State().crouched);
    }
}

TEST(Character_DoesNotPassThroughWall_Running)
{
    SimpleWorld w; AddFloor(w);
    w.AddStaticBox({ 0, 1.5f, 5 }, { 10, 1.5f, 0.1f }); // ściana z=4.9..5.1
    CharacterController c(w, {}, { 0, 0, 0 });
    float maxZ = 0;
    for (int i = 0; i < 600; ++i) { c.Update(Forward(true), kDt); maxZ = std::max(maxZ, c.State().position.z); }
    CHECK(maxZ <= 4.9f - 0.3f + 0.002f);
    CHECK(maxZ > 4.5f);
}

TEST(Character_SlidesAlongWall)
{
    SimpleWorld w; AddFloor(w);
    w.AddStaticBox({ 0, 1.5f, 5 }, { 10, 1.5f, 0.1f });
    CharacterController c(w, {}, { 0, 0, 4.0f });
    CharacterInput in; in.moveDirWorld = Normalize(Vec3{ 1, 0, 1 }); in.run = true;
    Run(c, in, 1.0f);
    CHECK(c.State().position.x > 2.0f);                      // posuwa się wzdłuż ściany
    CHECK(c.State().position.z <= 4.6f + 0.002f);            // ale nie wchodzi w nią
}

TEST(Character_CornerDoesNotTunnel)
{
    SimpleWorld w; AddFloor(w);
    w.AddStaticBox({ 5, 1.5f, 0 }, { 0.1f, 1.5f, 10 });  // ściana x=4.9
    w.AddStaticBox({ 0, 1.5f, 5 }, { 10, 1.5f, 0.1f });  // ściana z=4.9 (narożnik)
    CharacterController c(w, {}, { 3, 0, 3 });
    CharacterInput in; in.moveDirWorld = Normalize(Vec3{ 1, 0, 1 }); in.run = true;
    for (int i = 0; i < 300; ++i)
    {
        c.Update(in, kDt);
        CHECK(c.State().position.x <= 4.6f + 0.003f);
        CHECK(c.State().position.z <= 4.6f + 0.003f);
    }
}

TEST(Character_ClimbsStairs)
{
    SimpleWorld w; AddFloor(w);
    // 10 stopni po 0.2 m (głębokość 0.4 m), od z=2: wierzch i-tego stopnia na (i+1)*0.2
    for (int i = 0; i < 10; ++i)
    {
        const float top = (i + 1) * 0.2f;
        w.AddStaticBox({ 0, top * 0.5f, 2.0f + 0.4f * i + 0.2f }, { 2.0f, top * 0.5f, 0.2f });
    }
    w.AddStaticBox({ 0, 1.0f, 8.0f }, { 2.0f, 1.0f, 2.0f }); // podest y=2.0
    CharacterController c(w, {}, { 0, 0, 0 });
    Run(c, Forward(true), 1.6f);   // ~7 m: stopnie z=2..6, potem podest (z=6..10)
    CHECK(c.State().position.z > 6.0f);
    CHECK_NEAR(c.State().position.y, 2.0f, 0.01f);
    CHECK(c.State().grounded);
}

TEST(Character_DescendsStairsStayingGrounded)
{
    SimpleWorld w; AddFloor(w);
    for (int i = 0; i < 10; ++i)
    {
        const float top = (i + 1) * 0.2f;
        w.AddStaticBox({ 0, top * 0.5f, 2.0f + 0.4f * i + 0.2f }, { 2.0f, top * 0.5f, 0.2f });
    }
    w.AddStaticBox({ 0, 1.0f, 8.0f }, { 2.0f, 1.0f, 2.0f });
    CharacterController c(w, {}, { 0, 2.0f, 8.0f });
    int airborneFrames = 0;
    CharacterInput back; back.moveDirWorld = { 0, 0, -1 }; back.run = true;
    for (int i = 0; i < 300; ++i)
    {
        c.Update(back, kDt);
        if (!c.State().grounded) ++airborneFrames;
        if (c.State().position.z < 0.3f) break;
    }
    CHECK(airborneFrames <= 2);
    CHECK_NEAR(c.State().position.y, 0.0f, 0.01f);
}

TEST(Character_BlockedByTooHighStep)
{
    SimpleWorld w; AddFloor(w);
    w.AddStaticBox({ 0, 0.3f, 3 }, { 5, 0.3f, 1 }); // krawężnik 0.6 m > stepHeight 0.35
    CharacterController c(w, {}, { 0, 0, 0 });
    Run(c, Forward(true), 2.0f);
    CHECK(c.State().position.z < 2.0f - 0.3f + 0.003f);
    CHECK_NEAR(c.State().position.y, 0.0f, 0.01f);
}

TEST(Character_JumpHeightAndLanding)
{
    SimpleWorld w; AddFloor(w);
    CharacterParams p;
    CharacterController c(w, p, { 0, 0, 0 });
    Run(c, {}, 0.5f);
    CharacterInput j; j.jumpPressed = true;
    c.Update(j, kDt);
    float maxY = 0; bool landed = false;
    for (int i = 0; i < 200; ++i) { c.Update({}, kDt); maxY = std::max(maxY, c.State().position.y); landed |= c.State().justLanded; }
    const float expected = p.jumpSpeed * p.jumpSpeed / (2.0f * p.gravity);
    CHECK_NEAR(maxY, expected, 0.05f);
    CHECK(landed);
    CHECK(c.State().grounded);
}

TEST(Character_CoyoteTimeAllowsLateJump)
{
    SimpleWorld w;
    w.AddStaticBox({ 0, -0.5f, 0 }, { 20, 0.5f, 1 }); // wąski pas z=-1..1
    CharacterController c(w, {}, { 0, 0, 0.9f });
    for (int i = 0; i < 60 && c.State().grounded; ++i) c.Update(Forward(false), kDt);  // schodzi z krawędzi
    CHECK(!c.State().grounded);
    for (int i = 0; i < 3; ++i) c.Update({}, kDt);   // 50 ms po zejściu (< coyoteTime 100 ms)
    CharacterInput j; j.jumpPressed = true;
    c.Update(j, kDt);
    CHECK(c.State().justJumped);
}

TEST(Character_CrouchUnderLowCeiling)
{
    SimpleWorld w; AddFloor(w);
    w.AddStaticBox({ 0, 1.55f, 0 }, { 5, 0.1f, 5 }); // sufit od y=1.45 (niżej niż 1.8, wyżej niż 1.2)
    CharacterController c(w, {}, { 0, 0, 0 });
    CharacterInput in; in.crouchHeld = true;
    Run(c, in, 0.5f);
    CHECK(c.State().crouched);
    Run(c, {}, 0.5f);                                // puszczenie kucania pod sufitem
    CHECK(c.State().crouched);                       // nie wolno wstać
    CHECK_NEAR(c.State().height, 1.2f, 1e-4f);
}

TEST(Character_StandsUpWhenClear)
{
    SimpleWorld w; AddFloor(w);
    CharacterController c(w, {}, { 0, 0, 0 });
    CharacterInput in; in.crouchHeld = true;
    Run(c, in, 0.3f);
    CHECK(c.State().crouched);
    Run(c, {}, 0.3f);
    CHECK(!c.State().crouched);
    CHECK(c.State().grounded);
}

TEST(Character_CannotJumpWhileCrouched)
{
    SimpleWorld w; AddFloor(w);
    CharacterController c(w, {}, { 0, 0, 0 });
    CharacterInput in; in.crouchHeld = true;
    Run(c, in, 0.3f);
    in.jumpPressed = true;
    c.Update(in, kDt);
    CHECK(!c.State().justJumped);
}

TEST(Character_FrameRateIndependent_FixedStep)
{
    // Ta sama sekwencja wejść przy różnych FPS renderu daje IDENTYCZNY stan po N krokach fizyki.
    auto simulate = [](float fps) {
        SimpleWorld w; AddFloor(w);
        w.AddStaticBox({ 0, 1.5f, 6 }, { 10, 1.5f, 0.1f });
        CharacterController c(w, {}, { 0, 0, 0 });
        FixedStepper stepper(1.0f / 60.0f);
        int steps = 0;
        Vec3 atStep300{};
        const float frame = 1.0f / fps;
        for (float t = 0; steps < 300; t += frame)
        {
            stepper.Advance(frame, [&](float dt) {
                CharacterInput in; in.moveDirWorld = Normalize(Vec3{ 0.3f, 0, 1 }); in.run = (steps > 30);
                in.jumpPressed = (steps == 100);
                c.Update(in, dt);
                if (++steps == 300) atStep300 = c.State().position;
            });
        }
        return atStep300;
    };
    const Vec3 a = simulate(30), b = simulate(60), d = simulate(144), e = simulate(23.7f);
    CHECK_NEAR(Length(a - b), 0.0, 1e-6);
    CHECK_NEAR(Length(b - d), 0.0, 1e-6);
    CHECK_NEAR(Length(b - e), 0.0, 1e-6);
}

TEST(Camera_NoWallPenetration_AndRecovers)
{
    SimpleWorld w; AddFloor(w);
    w.AddStaticBox({ 0, 2, -1.2f }, { 10, 2, 0.1f }); // ściana za plecami postaci (z=-1.3..-1.1)
    CameraTPP cam;
    cam.SetYaw(0.0f); // forward=+z, kamera stoi za postacią (z ujemne)
    cam.Update(w, { 0, 0, 0 }, kDt);
    const CameraView& v = cam.View();
    CHECK(v.obstructed);
    CHECK(v.position.z >= -1.1f + 0.25f - 0.01f); // kula sondy nie przenika ściany
    CHECK(v.currentDistance < 3.0f);

    // Gracz odchodzi od ściany: kamera wraca stopniowo do pełnego dystansu
    float prev = v.currentDistance;
    for (int i = 0; i < 240; ++i) { cam.Update(w, { 0, 0, 6.0f }, kDt); CHECK(cam.View().currentDistance >= prev - 1e-4f); prev = cam.View().currentDistance; }
    CHECK_NEAR(cam.View().currentDistance, 3.0f, 0.05f);
}

TEST(Camera_PitchClampedAndFloorBlocks)
{
    SimpleWorld w; AddFloor(w);
    CameraTPP cam;
    cam.AddLook(0, -10.0f);   // do góry (pitch ujemny => kamera pod/ nad?) - clamp do minPitch
    cam.AddLook(0, +10.0f);
    CHECK_NEAR(cam.View().pitch, 75.0f * kDeg2Rad, 1e-4f);
    cam.Update(w, { 0, 0, 0 }, kDt);  // patrzenie w dół => kamera nad pivotem, bez kolizji z podłogą
    CHECK(cam.View().position.y > 0.2f);
    cam.AddLook(0, -20.0f);   // clamp dolny: kamera pod pivotem; podłoga ją zatrzymuje
    for (int i = 0; i < 5; ++i) cam.Update(w, { 0, 0, 0 }, kDt);
    CHECK(cam.View().position.y >= 0.25f - 0.01f);
}
