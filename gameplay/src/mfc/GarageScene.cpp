#include "GarageScene.h"

namespace eage::mfc
{
    namespace
    {
        constexpr Vec3 kConcrete{ 0.28f, 0.30f, 0.31f };
        constexpr Vec3 kWall{ 0.48f, 0.51f, 0.49f };
        constexpr Vec3 kRoof{ 0.20f, 0.23f, 0.26f };
        constexpr Vec3 kSteel{ 0.19f, 0.29f, 0.34f };
        constexpr Vec3 kWood{ 0.48f, 0.34f, 0.21f };
        constexpr Vec3 kYellow{ 0.82f, 0.59f, 0.12f };

        void AddBox(std::vector<GarageBox>& boxes, Vec3 center, Vec3 half,
                    Vec3 color, bool collidable = true)
        {
            boxes.push_back({ center, half, color, collidable });
        }

        void AddSideBench(std::vector<GarageBox>& boxes, float x)
        {
            // Work surface at y=0.90. No upper shelf obscures pickup targets.
            AddBox(boxes, { x, 0.85f, 5.325f }, { 0.60f, 0.05f, 4.0f }, kWood);
            AddBox(boxes, { x, 0.30f, 5.325f }, { 0.52f, 0.035f, 3.90f }, kSteel);
            for (float dx : { -0.46f, 0.46f })
                for (float z : { 1.60f, 5.325f, 9.05f })
                    AddBox(boxes, { x + dx, 0.40f, z }, { 0.065f, 0.40f, 0.065f }, kSteel);
        }
    }

    const std::vector<GarageBox>& GarageBoxes()
    {
        static const std::vector<GarageBox> boxes = [] {
            std::vector<GarageBox> result;
            result.reserve(64);

            // Continuous, level floor: yard x=-12..12, z=-10..16; top y=0.
            AddBox(result, { 0.0f, -0.15f, 3.0f }, { 12.0f, 0.15f, 13.0f }, kConcrete);

            // Interior spans x=-6..6 and z=0..12. There is no front wall/door.
            AddBox(result, { -6.10f, 1.70f, 6.0f }, { 0.10f, 1.70f, 6.0f }, kWall);
            AddBox(result, { 6.10f, 1.70f, 6.0f }, { 0.10f, 1.70f, 6.0f }, kWall);
            AddBox(result, { 0.0f, 1.70f, 12.10f }, { 6.20f, 1.70f, 0.10f }, kWall);
            AddBox(result, { 0.0f, 3.50f, 6.0f }, { 6.30f, 0.10f, 6.30f }, kRoof);
            // Lintel leaves 2.8 m of entrance height for the FPP character.
            AddBox(result, { 0.0f, 3.10f, 0.0f }, { 6.20f, 0.30f, 0.12f }, kSteel);
            for (float z : { 3.0f, 6.0f, 9.0f })
                AddBox(result, { 0.0f, 3.30f, z }, { 6.0f, 0.10f, 0.08f }, kSteel);

            // Three benches hold eight parts each. Side aisles remain over 2 m wide.
            AddSideBench(result, -4.75f);
            AddSideBench(result, 4.75f);
            AddBox(result, { 0.0f, 0.85f, 10.60f }, { 4.0f, 0.05f, 0.60f }, kWood);
            AddBox(result, { 0.0f, 0.30f, 10.60f }, { 3.90f, 0.035f, 0.52f }, kSteel);
            for (float x : { -3.70f, 0.0f, 3.70f })
                for (float z : { 10.14f, 11.06f })
                    AddBox(result, { x, 0.40f, z }, { 0.065f, 0.40f, 0.065f }, kSteel);

            // Assembly stand: top y=0.90, footprint 2 x 1.5 m, accessible on all sides.
            AddBox(result, { 0.0f, 0.84f, 5.0f }, { 1.0f, 0.06f, 0.75f }, kSteel);
            AddBox(result, { 0.0f, 0.10f, 5.0f }, { 0.88f, 0.10f, 0.62f }, kYellow);
            for (float x : { -0.80f, 0.80f })
                for (float z : { 4.45f, 5.55f })
                    AddBox(result, { x, 0.46f, z }, { 0.07f, 0.34f, 0.07f }, kYellow);

            // Paint and a slim pegboard are decorative boxes, not hidden obstacles.
            for (float x : { -1.60f, 1.60f })
                AddBox(result, { x, 0.004f, 5.0f }, { 0.025f, 0.004f, 1.35f }, kYellow, false);
            for (float z : { 3.65f, 6.35f })
                AddBox(result, { 0.0f, 0.004f, z }, { 1.625f, 0.004f, 0.025f }, kYellow, false);
            AddBox(result, { 0.0f, 2.05f, 11.975f }, { 2.80f, 0.65f, 0.025f },
                   { 0.30f, 0.32f, 0.31f });
            // Small original wall-mounted storage panels; safely above the benches.
            AddBox(result, { -5.97f, 2.25f, 3.0f }, { 0.03f, 0.42f, 0.85f },
                   { 0.46f, 0.17f, 0.14f });
            AddBox(result, { 5.97f, 2.25f, 7.0f }, { 0.03f, 0.42f, 0.85f },
                   { 0.21f, 0.34f, 0.37f });
            return result;
        }();
        return boxes;
    }

    const std::vector<Vec3>& GaragePartSlots()
    {
        static const std::vector<Vec3> slots = [] {
            std::vector<Vec3> result;
            result.reserve(24);
            for (float x : { -4.65f, 4.65f })
                for (int i = 0; i < 8; ++i)
                    result.push_back({ x, 1.05f, 2.0f + 0.95f * static_cast<float>(i) });
            for (int i = 0; i < 8; ++i)
                result.push_back({ -3.325f + 0.95f * static_cast<float>(i), 1.05f, 10.60f });
            return result;
        }();
        return slots;
    }

    void LoadGarageCollision(physics::IPhysicsWorld& world)
    {
        for (const GarageBox& box : GarageBoxes())
            if (box.collidable)
                world.AddStaticBox(box.center, box.half, physics::LayerStatic);
    }
}
