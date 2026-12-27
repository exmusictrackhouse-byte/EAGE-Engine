#include "TestFramework.h"
#include "../src/mfc/GarageScene.h"
#include "../src/physics/CharacterController.h"
#include "../src/physics/SimpleWorld.h"
#include <algorithm>
#include <cstdio>

using namespace eage::math;
using namespace eage::physics;
using namespace eage::mfc;

namespace
{
    constexpr float kDt = 1.0f / 60.0f;

    void Run(CharacterController& character, Vec3 direction, int ticks, bool running = false)
    {
        CharacterInput input;
        input.moveDirWorld = direction;
        input.run = running;
        for (int i = 0; i < ticks; ++i) character.Update(input, kDt);
    }

    bool WalkTo(CharacterController& character, Vec3 feetTarget)
    {
        for (int i = 0; i < 600; ++i)
        {
            const Vec3 delta = Horizontal(feetTarget - character.State().position);
            if (Length(delta) < 0.045f)
            {
                Run(character, {}, 5);
                return Length(Horizontal(feetTarget - character.State().position)) < 0.07f;
            }
            CharacterInput input;
            input.moveDirWorld = Normalize(delta);
            character.Update(input, kDt);
        }
        return false;
    }
}

TEST(Garage_SpawnSettlesOnYard)
{
    SimpleWorld world;
    LoadGarageCollision(world);
    CharacterController character(world, {}, GarageSpawn());
    Run(character, {}, 60);
    CHECK(character.State().grounded);
    CHECK_NEAR(character.State().position.x, 0.0f, 0.002f);
    CHECK_NEAR(character.State().position.y, 0.0f, 0.002f);
    CHECK_NEAR(character.State().position.z, -4.0f, 0.002f);
}

TEST(Garage_EntranceOpenAndStandStopsPlayer)
{
    SimpleWorld world;
    LoadGarageCollision(world);
    CharacterController character(world, {}, GarageSpawn());
    Run(character, { 0, 0, 1 }, 360);
    CHECK(character.State().grounded);
    CHECK_NEAR(character.State().position.y, 0.0f, 0.005f);
    CHECK(character.State().position.z > 3.90f);
    CHECK(character.State().position.z <= 3.955f); // front of stand 4.25 minus capsule radius
    CHECK_NEAR(character.State().position.x, 0.0f, 0.005f);
}

TEST(Garage_SideAndRearWallsBlockRunning)
{
    SimpleWorld world;
    LoadGarageCollision(world);
    for (float sign : { -1.0f, 1.0f })
    {
        CharacterController character(world, {}, { 0.0f, 0.0f, 0.50f });
        Run(character, { sign, 0, 0 }, 360, true);
        CHECK(sign * character.State().position.x > 5.60f);
        CHECK(sign * character.State().position.x <= 5.705f);
        CHECK_NEAR(character.State().position.y, 0.0f, 0.005f);
    }
    // The 0.8 m gap between the rear bench and wall accommodates the capsule.
    CharacterController rear(world, {}, { 4.8f, 0.0f, 11.0f });
    Run(rear, { 0, 0, 1 }, 240, true);
    CHECK(rear.State().position.z > 11.60f);
    CHECK(rear.State().position.z <= 11.705f);
    CHECK_NEAR(rear.State().position.y, 0.0f, 0.005f);
}

TEST(Garage_AssemblyStandAccessibleFromEverySide)
{
    SimpleWorld world;
    LoadGarageCollision(world);
    CharacterController character(world, {}, GarageSpawn());
    for (Vec3 waypoint : { Vec3{ 0, 0, 3 }, Vec3{ -2, 0, 3 }, Vec3{ -2, 0, 7 },
                           Vec3{ 2, 0, 7 }, Vec3{ 2, 0, 3 }, Vec3{ 0, 0, 3 } })
    {
        CHECK(WalkTo(character, waypoint));
        CHECK(character.State().grounded);
        CHECK_NEAR(character.State().position.y, 0.0f, 0.005f);
    }
}

TEST(Garage_All24PartSlotsHaveReachableUnobstructedApproaches)
{
    SimpleWorld world;
    LoadGarageCollision(world);
    const auto& slots = GaragePartSlots();
    CHECK(slots.size() == 24);
    for (std::size_t index = 0; index < slots.size(); ++index)
    {
        CharacterController character(world, {}, GarageSpawn());
        CHECK(WalkTo(character, { 0, 0, 1 }));
        const Vec3 slot = slots[index];
        if (index < 16)
        {
            const float aisleX = index < 8 ? -3.20f : 3.20f;
            CHECK(WalkTo(character, { aisleX, 0, 1 }));
            CHECK(WalkTo(character, { aisleX, 0, slot.z }));
        }
        else
        {
            CHECK(WalkTo(character, { -2.50f, 0, 1 }));
            CHECK(WalkTo(character, { -2.50f, 0, 9.0f }));
            CHECK(WalkTo(character, { slot.x, 0, 9.0f }));
        }
        CHECK(character.State().grounded);
        CHECK_NEAR(character.State().position.y, 0.0f, 0.005f);
        CHECK(Length(slot - character.EyePosition()) < 2.0f);
        CHECK(!world.Raycast(character.EyePosition(), slot, kWorldMask).hit);
        CHECK(slot.y >= 0.9f && slot.y <= 1.6f);
        for (std::size_t other = 0; other < index; ++other)
            CHECK(Length(slot - slots[other]) >= 0.90f);
    }
}

TEST(Garage_RaycastFindsRealWorkSurfaces)
{
    SimpleWorld world;
    LoadGarageCollision(world);
    const Vec3 anchor = GarageStandCenter();
    const RayHit stand = world.Raycast({ anchor.x, 2.5f, anchor.z },
                                       { anchor.x, 0.1f, anchor.z }, kWorldMask);
    CHECK(stand.hit);
    CHECK_NEAR(stand.point.y, GarageWorkSurfaceHeight(), 0.002f);
    CHECK_NEAR(stand.normal.y, 1.0f, 0.001f);
    for (const Vec3& slot : GaragePartSlots())
    {
        const RayHit bench = world.Raycast({ slot.x, 1.7f, slot.z },
                                           { slot.x, 0.1f, slot.z }, kWorldMask);
        CHECK(bench.hit);
        CHECK_NEAR(bench.point.y, GarageWorkSurfaceHeight(), 0.002f);
        CHECK_NEAR(bench.normal.y, 1.0f, 0.001f);
    }
}

// Standalone executable: do not link this file together with tests/test_main.cpp.
int main()
{
    int failedCases = 0;
    for (const auto& test : eagetest::Registry())
    {
        const int before = eagetest::Failures();
        test.fn();
        const bool passed = eagetest::Failures() == before;
        if (!passed) ++failedCases;
        std::printf("[%s] %s\n", passed ? " OK " : "FAIL", test.name);
    }
    std::printf("\nGarage: %zu cases, %d failed\n", eagetest::Registry().size(), failedCases);
    return failedCases == 0 ? 0 : 1;
}
