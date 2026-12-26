#include "TestFramework.h"
#include "../src/physics/Interaction.h"
#include "../src/physics/SimpleWorld.h"

using namespace eage::physics;
using namespace eage::math;

namespace
{
    constexpr float kDt = 1.0f / 60.0f;
    void AddFloor(SimpleWorld& w) { w.AddStaticBox({ 0, -0.5f, 0 }, { 20, 0.5f, 20 }); }
    // Ściana z=5 z otworem na drzwi x=0..0.9; drzwi zawias w (0,0,5), skrzydło zamknięte wzdłuż +X.
    void AddWallWithDoorway(SimpleWorld& w)
    {
        w.AddStaticBox({ -5.5f, 1.5f, 5 }, { 5.5f, 1.5f, 0.1f });   // x<0
        w.AddStaticBox({ 5.45f, 1.5f, 5 }, { 4.55f, 1.5f, 0.1f });  // x>0.9
        w.AddStaticBox({ 0.45f, 2.5f, 5 }, { 0.45f, 0.5f, 0.1f });  // nadproże
    }
    DoorDesc MakeDoor(bool locked = false, int key = 0)
    {
        DoorDesc d;
        d.hinge = { 0, 0, 5 };
        d.closedDir = { 1, 0, 0 };
        d.openDir = { 0, 0, -1 };   // otwiera się w stronę gracza (z<5)
        d.width = 0.9f; d.height = 2.0f; d.thickness = 0.08f;
        d.locked = locked; d.keyItemType = key;
        return d;
    }
    bool WalkThrough(SimpleWorld&, InteractionSystem& is, CharacterController& c, float seconds)
    {
        CharacterInput in; in.moveDirWorld = { 0, 0, 1 };
        in.moveDirWorld = Normalize(Vec3{ 0.45f - c.State().position.x, 0, 1.0f });
        for (int i = 0; i < static_cast<int>(seconds / kDt); ++i)
        {
            is.Update(kDt);
            c.Update(in, kDt);
            if (c.State().position.z > 6.5f) return true;
        }
        return false;
    }
}

TEST(Door_ClosedBlocks_OpenPasses)
{
    SimpleWorld w; AddFloor(w); AddWallWithDoorway(w);
    InteractionSystem is(w);
    const DoorId door = is.AddDoor(MakeDoor());
    {
        CharacterController c(w, {}, { 0.45f, 0, 3.0f });
        CHECK(!WalkThrough(w, is, c, 4.0f));            // zamknięte: nie przejdzie
        CHECK(c.State().position.z < 4.8f);
    }
    CharacterController c(w, {}, { 0.45f, 0, 3.0f });
    Inventory inv;
    const Target t = is.FindTarget(c.EyePosition(), { 0, 0, 1 }, 3.0f);
    CHECK(t.kind == Target::Kind::Door);
    CHECK(t.id == door);
    CHECK(is.Interact(t, inv));
    for (int i = 0; i < 70; ++i) is.Update(kDt);        // > 0.8 s
    CHECK_NEAR(std::fabs(is.DoorAngle(door)), kPi * 0.5f, 1e-3f);
    CHECK(WalkThrough(w, is, c, 4.0f));                 // otwarte: przechodzi
}

TEST(Door_AngleSignMatchesOpenDirection)
{
    SimpleWorld w; InteractionSystem is(w);
    DoorDesc d = MakeDoor();           // closed +X, open -Z  => XMMatrixRotationY(+90°) mapuje +X -> -Z
    const DoorId id = is.AddDoor(d);
    Inventory inv;
    is.Interact({ Target::Kind::Door, id, 0 }, inv);
    for (int i = 0; i < 70; ++i) is.Update(kDt);
    CHECK_NEAR(is.DoorAngle(id), kPi * 0.5f, 1e-3f);
    DoorDesc d2 = MakeDoor(); d2.openDir = { 0, 0, 1 };
    const DoorId id2 = is.AddDoor(d2);
    is.Interact({ Target::Kind::Door, id2, 0 }, inv);
    for (int i = 0; i < 70; ++i) is.Update(kDt);
    CHECK_NEAR(is.DoorAngle(id2), -kPi * 0.5f, 1e-3f);
}

TEST(Door_LockedNeedsKey_ItemPickup)
{
    SimpleWorld w; AddFloor(w);
    InteractionSystem is(w);
    const DoorId door = is.AddDoor(MakeDoor(true, 42));
    const ItemId key = is.AddItem(42, "Klucz", { 1.0f, 0.9f, 2.0f }, { 0.05f, 0.05f, 0.1f });
    Inventory inv;

    CHECK(is.Interact({ Target::Kind::Door, door, 0 }, inv));  // zamknięte, brak klucza
    auto ev = is.TakeEvents();
    CHECK(ev.size() == 1 && ev[0].type == InteractionEvent::Type::DoorLocked);
    CHECK(!is.DoorIsOpen(door));

    const Target t = is.FindTarget({ 1.0f, 0.9f, 0.0f }, { 0, 0, 1 }, 3.0f);
    CHECK(t.kind == Target::Kind::Item);
    CHECK(is.Interact(t, inv));
    CHECK(inv.Has(42));
    CHECK(!is.ItemExists(key));
    CHECK(is.FindTarget({ 1.0f, 0.9f, 0.0f }, { 0, 0, 1 }, 3.0f).kind == Target::Kind::None); // zniknął ze świata

    CHECK(is.Interact({ Target::Kind::Door, door, 0 }, inv));  // teraz odblokuje i otworzy
    CHECK(is.DoorIsOpen(door));
}

TEST(Door_DoesNotCrushCharacterInDoorway)
{
    SimpleWorld w; AddFloor(w); AddWallWithDoorway(w);
    InteractionSystem is(w);
    const DoorId door = is.AddDoor(MakeDoor());
    CharacterController c(w, {}, { 0.45f, 0, 3.5f });
    is.RegisterOccupant(&c);
    Inventory inv;
    is.Interact({ Target::Kind::Door, door, 0 }, inv);                    // otwórz
    for (int i = 0; i < 70; ++i) { is.Update(kDt); c.Update({}, kDt); }
    CHECK(is.DoorIsOpen(door));
    CharacterInput walk; walk.moveDirWorld = { 0, 0, 1 };
    for (int i = 0; i < 400 && c.State().position.z < 5.0f; ++i) { is.Update(kDt); c.Update(walk, kDt); }
    for (int i = 0; i < 30; ++i) { is.Update(kDt); c.Update({}, kDt); }   // stoi w progu
    CHECK_NEAR(c.State().position.z, 5.0f, 0.1f);
    const float zBefore = c.State().position.z;
    is.TakeEvents();
    is.Interact({ Target::Kind::Door, door, 0 }, inv);                    // próba zamknięcia na postaci
    bool blocked = false;
    for (int i = 0; i < 90; ++i)
    {
        is.Update(kDt); c.Update({}, kDt);
        for (auto& e : is.TakeEvents()) blocked |= (e.type == InteractionEvent::Type::DoorBlocked);
    }
    CHECK(blocked);
    CHECK(is.DoorIsOpen(door));                                            // wróciły do otwartego
    CHECK_NEAR(c.State().position.z, zBefore, 0.05f);                      // postać nie została wypchnięta
}

TEST(Interaction_RayBlockedByWall)
{
    SimpleWorld w; AddFloor(w);
    w.AddStaticBox({ 0, 1.5f, 2 }, { 5, 1.5f, 0.1f });
    InteractionSystem is(w);
    is.AddItem(1, "Przedmiot", { 0, 0.9f, 3.0f }, { 0.1f, 0.1f, 0.1f });
    CHECK(is.FindTarget({ 0, 0.9f, 0 }, { 0, 0, 1 }, 5.0f).kind == Target::Kind::None); // za ścianą
}

TEST(Dynamics_BoxFallsAndRestsOnFloor)
{
    SimpleWorld w; AddFloor(w);
    const BodyId b = w.AddDynamicBox({ 0, 3.0f, 0 }, { 0.25f, 0.25f, 0.25f }, 2.0f);
    for (int i = 0; i < 300; ++i) w.Step(kDt);
    Vec3 c; Quat q;
    CHECK(w.GetBodyPose(b, c, q));
    CHECK_NEAR(c.y, 0.25f, 1e-3f);
}
