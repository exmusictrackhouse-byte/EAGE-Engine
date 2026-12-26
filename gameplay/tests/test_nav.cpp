#include <chrono>
#include "TestFramework.h"
#include "../src/ai/NpcAgent.h"
#include "../src/physics/SimpleWorld.h"

using namespace eage::physics;
using namespace eage::ai;
using namespace eage::math;

namespace
{
    constexpr float kDt = 1.0f / 60.0f;
    NavParams Params()
    {
        NavParams p;
        p.boundsMin = { -6, -1, -2 }; p.boundsMax = { 6, 4, 14 };
        p.cellSize = 0.25f; // < głębokość stopnia (0.4 m): sąsiednie komórki różnią się najwyżej o jeden ryzer
        return p;
    }
    // Podłoga, ściana z=5 z przejściem w x∈[3,4.5], schody (10 x 0.2 m) w z=7..11 i podest y=2 w z=11..14.
    void BuildLevel(SimpleWorld& w)
    {
        w.AddStaticBox({ 0, -0.5f, 6 }, { 8, 0.5f, 12 });
        w.AddStaticBox({ -1.5f, 1.5f, 5 }, { 4.5f, 1.5f, 0.1f });   // x -6..3
        w.AddStaticBox({ 5.25f, 1.5f, 5 }, { 0.75f, 1.5f, 0.1f });  // x 4.5..6
        for (int i = 0; i < 10; ++i)
        {
            const float top = (i + 1) * 0.2f;
            w.AddStaticBox({ 0, top * 0.5f, 7.0f + 0.4f * i + 0.2f }, { 2.0f, top * 0.5f, 0.2f });
        }
        w.AddStaticBox({ 0, 1.0f, 12.5f }, { 2.0f, 1.0f, 1.5f }); // podest y=2 z=11..14
    }
}

TEST(Nav_PathAroundWall_ThroughGap)
{
    SimpleWorld w; BuildLevel(w);
    NavGrid nav(Params()); nav.Build(w);
    CHECK(nav.NodeCount() > 100);
    std::vector<Vec3> path;
    CHECK(nav.FindPath(w, { -3, 0, 2 }, { -3, 0, 8 }, path));
    bool throughGap = false;
    for (auto& p : path) if (std::fabs(p.z - 5.0f) < 0.6f && p.x > 3.1f && p.x < 4.4f) throughGap = true;
    CHECK(throughGap);
    // brak punktu ścieżki wewnątrz ściany
    for (auto& p : path) CHECK(!(std::fabs(p.z - 5.0f) < 0.1f && (p.x < 3.0f || p.x > 4.5f)));
}

TEST(Nav_NoPathToEnclosedOrOutside)
{
    SimpleWorld w; BuildLevel(w);
    // zamknij przejście
    w.AddStaticBox({ 3.75f, 1.5f, 5 }, { 0.75f, 1.5f, 0.1f });
    NavGrid nav(Params()); nav.Build(w);
    std::vector<Vec3> path;
    CHECK(!nav.FindPath(w, { -3, 0, 2 }, { -3, 0, 8 }, path));
}

TEST(Nav_ClosedDoorBlocksAndOpenAllows)
{
    SimpleWorld w; BuildLevel(w);
    const BodyId door = w.AddStaticBox({ 3.75f, 1.0f, 5 }, { 0.75f, 1.0f, 0.04f }, LayerDoor);
    NavGrid nav(Params()); nav.Build(w);
    std::vector<Vec3> path;
    CHECK(!nav.FindPath(w, { -3, 0, 2 }, { -3, 0, 8 }, path));      // drzwi zamknięte
    w.SetEnabled(door, false);                                      // otwarte: bez przebudowy siatki
    CHECK(nav.FindPath(w, { -3, 0, 2 }, { -3, 0, 8 }, path));
}

TEST(Nav_PathUsesStairsToUpperLevel)
{
    SimpleWorld w; BuildLevel(w);
    NavGrid nav(Params()); nav.Build(w);
    std::vector<Vec3> path;
    CHECK(nav.FindPath(w, { 3.75f, 0, 6 }, { 0, 2.0f, 13 }, path));
    CHECK(!path.empty());
    if (!path.empty()) CHECK_NEAR(path.back().y, 2.0f, 0.06f);
}

TEST(Npc_WalksToTarget_AroundWallAndUpStairs)
{
    SimpleWorld w; BuildLevel(w);
    NavGrid nav(Params()); nav.Build(w);
    NpcAgent npc(w, nav, {}, { -3, 0, 2 });
    npc.SetTarget({ 0, 2.0f, 13 });
    CHECK(npc.GetStatus() == NpcAgent::Status::Moving);
    for (int i = 0; i < 60 * 30 && npc.GetStatus() == NpcAgent::Status::Moving; ++i)
    {
        npc.Update(kDt);
        const Vec3 p = npc.Controller().State().position;
        CHECK(!(std::fabs(p.z - 5.0f) < 0.4f && (p.x < 3.3f || p.x > 4.2f) && p.y < 0.5f && p.z > 4.65f && p.z < 5.35f && (p.x < 3.0f || p.x > 4.5f))); // nie wchodzi w ścianę
    }
    CHECK(npc.GetStatus() == NpcAgent::Status::Arrived);
    const Vec3 p = npc.Controller().State().position;
    CHECK_NEAR(p.y, 2.0f, 0.02f);
    CHECK(Length(Horizontal(p - Vec3{ 0, 0, 13 })) < 0.6f);
}

TEST(Npc_ReportsNoPath)
{
    SimpleWorld w; BuildLevel(w);
    NavGrid nav(Params()); nav.Build(w);
    NpcAgent npc(w, nav, {}, { -3, 0, 2 });
    npc.SetTarget({ 50, 0, 50 });
    CHECK(npc.GetStatus() == NpcAgent::Status::NoPath);
}

TEST(Bench_PrintTimings)
{
    // Pomiar orientacyjny na maszynie, na której uruchomiono testy (NIE na i7-920). Nie asercja wydajności.
    using clk = std::chrono::steady_clock;
    SimpleWorld w; BuildLevel(w);
    for (int i = 0; i < 150; ++i) w.AddStaticBox({ -5.0f + (i % 10) * 0.9f, 0.5f, -1.5f + (i / 10) * 0.05f }, { 0.1f, 0.5f, 0.1f }); // dodatkowe bryły
    auto t0 = clk::now();
    NavGrid nav(Params()); nav.Build(w);
    auto t1 = clk::now();
    std::vector<Vec3> path; nav.FindPath(w, { -3, 0, 2 }, { 0, 2.0f, 13 }, path);
    auto t2 = clk::now();
    CharacterController c(w, {}, { 0, 0, 0 });
    CharacterInput in; in.moveDirWorld = { 0, 0, 1 }; in.run = true;
    for (int i = 0; i < 20000; ++i) c.Update(in, kDt);
    auto t3 = clk::now();
    auto ms = [](auto a, auto b) { return std::chrono::duration<double, std::milli>(b - a).count(); };
    std::printf("    [bench] NavGrid::Build=%.1f ms (%zu wezlow), FindPath=%.2f ms (%zu ekspansji), Character::Update=%.2f us/tick\n",
                ms(t0, t1), nav.NodeCount(), ms(t1, t2), nav.LastExpanded(), ms(t2, t3) * 1000.0 / 20000.0);
    CHECK(true);
}
