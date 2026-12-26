// Demo konsolowe bez grafiki: pokazuje pełny cykl użycia API (fizyka -> gracz -> kamera -> interakcje -> NPC -> animacja).
// Kompiluje się na SimpleWorld; w grze podmień na BulletWorld (jedna linia).
#include "../src/ai/NpcAgent.h"
#include "../src/animation/CharacterAnimDriver.h"
#include "../src/physics/CameraTPP.h"
#include "../src/physics/Interaction.h"
#include "../src/physics/SimpleWorld.h"
#include <cstdio>

using namespace eage;
using namespace eage::physics;
using namespace eage::math;

int main()
{
    SimpleWorld world;                                         // BulletWorld world; <- w grze
    world.AddStaticBox({ 0, -0.5f, 5 }, { 10, 0.5f, 10 });    // podłoga
    world.AddStaticBox({ -4.45f, 1.5f, 5 }, { 3.55f, 1.5f, 0.1f }); // ściana z=5 z otworem x=-0.9..0
    world.AddStaticBox({ 5.05f, 1.5f, 5 }, { 5.05f, 1.5f, 0.1f });
    world.AddStaticBox({ -0.45f, 2.5f, 5 }, { 0.45f, 0.5f, 0.1f });

    InteractionSystem interactions(world);
    DoorDesc dd; dd.hinge = { 0, 0, 5 }; dd.closedDir = { -1, 0, 0 }; dd.openDir = { 0, 0, -1 }; dd.width = 0.9f;
    const DoorId door = interactions.AddDoor(dd);
    interactions.AddItem(7, "Klucz", { 0.8f, 0.9f, 2.0f }, { 0.05f, 0.05f, 0.05f });

    CharacterController player(world, {}, { -0.45f, 0, 2.0f });
    interactions.RegisterOccupant(&player);
    CameraTPP camera;
    Inventory inv;

    // Animacja: szkielet-atrapa i jeden klip (w grze: dane z importera modelu)
    auto skel = std::make_shared<anim::Skeleton>();
    skel->AddJoint("root", -1, {});
    skel->Finalize();
    anim::Animator animator(skel);
    auto clip = std::make_shared<anim::AnimationClip>(); clip->duration = 1.0f; clip->tracks.resize(1);
    anim::AnimState idle; idle.name = "Idle"; idle.entries = { { clip, 0.0f } };
    anim::AnimState loco; loco.name = "Locomotion"; loco.entries = { { clip, 0.0f }, { clip, 4.5f } };
    animator.AddState(idle); animator.AddState(loco);
    anim::CharacterAnimDriver animDriver(animator);

    FixedStepper stepper(1.0f / 60.0f);
    float t = 0.0f;
    const float frameDt = 1.0f / 144.0f;   // render szybszy niż fizyka - wynik symulacji bez znaczenia dla FPS
    const Vec3 keyPos{ 0.8f, 0.9f, 2.0f };
    enum class Phase { PickKey, WalkToDoor, OpenDoor, WalkThrough } phase = Phase::PickKey;

    player.Teleport({ 0.8f, 0, 1.0f });
    for (int frame = 0; frame < 144 * 8; ++frame)
    {
        t += frameDt;
        stepper.Advance(frameDt, [&](float dt) {
            CharacterInput in;
            const Vec3 p = player.State().position;
            switch (phase)
            {
            case Phase::PickKey:   // "E" skierowane na klucz
            {
                const Vec3 eye = player.EyePosition();
                const Target tg = interactions.FindTarget(eye, keyPos - eye, 2.0f);
                if (t > 0.3f && interactions.Interact(tg, inv)) phase = Phase::WalkToDoor;
                break;
            }
            case Phase::WalkToDoor:
                in.moveDirWorld = Normalize(Vec3{ -0.45f - p.x, 0, 3.8f - p.z });
                in.run = true;
                if (p.z > 3.6f) phase = Phase::OpenDoor;
                break;
            case Phase::OpenDoor:
            {
                const Vec3 eye = player.EyePosition();
                const Target tg = interactions.FindTarget(eye, { 0, 0, 1 }, 3.0f);
                if (tg.kind == Target::Kind::Door && interactions.Interact(tg, inv)) phase = Phase::WalkThrough;
                break;
            }
            case Phase::WalkThrough:
                if (interactions.DoorAngle(door) < -1.4f)
                    in.moveDirWorld = Normalize(Vec3{ -0.45f - p.x, 0, 1.0f });
                break;
            }
            player.Update(in, dt);
            interactions.Update(dt);
            animDriver.Update(player.State());
            animator.Tick(dt, 2.0f);
        });
        camera.Update(world, player.State().position, frameDt);
        if (frame % 144 == 0)
            std::printf("t=%.1fs  gracz=(%.2f, %.2f, %.2f)  kamera=(%.2f, %.2f, %.2f)  drzwi=%.0f st.  klucze=%zu  stan_anim=%d\n",
                        t, player.State().position.x, player.State().position.y, player.State().position.z,
                        camera.View().position.x, camera.View().position.y, camera.View().position.z,
                        interactions.DoorAngle(door) / kDeg2Rad, inv.Count(), animator.CurrentState());
    }
    std::printf("Demo zakonczone.\n");
    return 0;
}
