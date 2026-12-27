#pragma once
// Original MFC workshop blockout. Metres, Y up, open entrance facing -Z.
// Rendering and physics consume the same boxes so visible furniture has matching collision.
#include "../physics/PhysicsWorld.h"
#include <vector>

namespace eage::mfc
{
    using math::Vec3;

    struct GarageBox
    {
        Vec3 center;
        Vec3 half;
        Vec3 color;
        bool collidable = true;
    };

    // Sizes are half-extents; render a unit cube scaled by (half * 2).
    const std::vector<GarageBox>& GarageBoxes();

    // Part centre / pickup anchor positions, not table surfaces:
    // 0..7 left bench, 8..15 right bench, 16..23 rear bench.
    // Slots are deliberately separated by 0.95 m for first-person aiming.
    const std::vector<Vec3>& GaragePartSlots();

    // Call once on a fresh world. Adds only collidable GarageBoxes as LayerStatic.
    // This function does not clear unrelated bodies or own their lifetime.
    void LoadGarageCollision(physics::IPhysicsWorld& world);

    // Feet position. Camera yaw zero looks through the open entrance along +Z.
    constexpr Vec3 GarageSpawn() { return { 0.0f, 0.0f, -4.0f }; }

    // Engine assembly / interaction anchor, 0.15 m above the stand's top.
    constexpr Vec3 GarageStandCenter() { return { 0.0f, 1.05f, 5.0f }; }
    constexpr float GarageWorkSurfaceHeight() { return 0.90f; }
}
