#include "TestFramework.h"
#include "../src/animation/Animator.h"
#include "../src/animation/CharacterAnimDriver.h"

using namespace eage::anim;
using namespace eage::math;

namespace
{
    std::shared_ptr<Skeleton> MakeChain()
    {
        auto s = std::make_shared<Skeleton>();
        s->AddJoint("root", -1, { { 0, 0, 0 }, {}, { 1, 1, 1 } });
        s->AddJoint("mid", 0, { { 0, 1, 0 }, {}, { 1, 1, 1 } });
        s->AddJoint("tip", 1, { { 0, 1, 0 }, {}, { 1, 1, 1 } });
        s->Finalize();
        return s;
    }
    // klip: obrót kości "mid" wokół Z od 0 do angle w czasie duration
    std::shared_ptr<AnimationClip> MakeBend(float angle, float duration, bool loop = true)
    {
        auto c = std::make_shared<AnimationClip>();
        c->duration = duration; c->loop = loop; c->tracks.resize(3);
        c->tracks[1].rot.times = { 0.0f, duration };
        c->tracks[1].rot.values = { QuatFromAxisAngle({ 0, 0, 1 }, 0.0f), QuatFromAxisAngle({ 0, 0, 1 }, angle) };
        return c;
    }
    std::shared_ptr<AnimationClip> MakeConst(float angle, float duration = 1.0f)
    {
        auto c = std::make_shared<AnimationClip>();
        c->duration = duration; c->tracks.resize(3);
        c->tracks[1].rot.times = { 0.0f }; c->tracks[1].rot.values = { QuatFromAxisAngle({ 0, 0, 1 }, angle) };
        return c;
    }
    AnimState Single(const char* n, std::shared_ptr<AnimationClip> c, bool loop = true)
    { AnimState s; s.name = n; s.loop = loop; s.entries = { { std::move(c), 0.0f } }; return s; }
}

TEST(Anim_BindPoseSkinIsIdentity)
{
    auto sk = MakeChain();
    CHECK(sk->Valid());
    std::vector<Mat4> g, skin;
    ComputeGlobals(*sk, sk->bindPose, g);
    ComputeSkinMatrices(*sk, g, skin);
    for (auto& m : skin)
        for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j)
            CHECK_NEAR(m.m[i][j], i == j ? 1.0f : 0.0f, 1e-5f);
}

TEST(Anim_SkinningMovesTipCorrectly)
{
    auto sk = MakeChain();
    auto clip = MakeBend(kPi * 0.5f, 1.0f);
    Pose pose; SampleClip(*sk, *clip, 0.5f, pose);       // 45° wokół Z
    std::vector<Mat4> g, skin; ComputeGlobals(*sk, pose, g); ComputeSkinMatrices(*sk, g, skin);
    const Vec3 p = TransformPoint({ 0, 2, 0 }, skin[2]);  // wierzchołek wiązany do "tip", w bindzie (0,2,0)
    const float th = kPi * 0.25f;
    CHECK_NEAR(p.x, -std::sin(th), 1e-4f);
    CHECK_NEAR(p.y, 1.0f + std::cos(th), 1e-4f);
    CHECK_NEAR(p.z, 0.0f, 1e-5f);
}

TEST(Anim_LoopAndClamp)
{
    auto sk = MakeChain();
    Pose a, b;
    auto loop = MakeBend(1.0f, 1.0f, true), once = MakeBend(1.0f, 1.0f, false);
    SampleClip(*sk, *loop, 1.25f, a); SampleClip(*sk, *loop, 0.25f, b);
    CHECK_NEAR(a[1].r.z, b[1].r.z, 1e-5f);
    SampleClip(*sk, *once, 5.0f, a); SampleClip(*sk, *once, 1.0f, b);
    CHECK_NEAR(a[1].r.z, b[1].r.z, 1e-5f);
}

TEST(Anim_NlerpTakesShortestArc)
{
    const Quat a = QuatFromAxisAngle({ 0, 0, 1 }, 0.1f);
    const Quat b0 = QuatFromAxisAngle({ 0, 0, 1 }, 0.3f);
    const Quat b = { -b0.x, -b0.y, -b0.z, -b0.w };   // ta sama rotacja, przeciwny znak
    const Quat m = Nlerp(a, b, 0.5f);
    const Vec3 v = Rotate(m, { 1, 0, 0 });
    CHECK_NEAR(std::atan2(v.y, v.x), 0.2f, 1e-3f);
}

TEST(Animator_CrossfadeHalfway)
{
    auto sk = MakeChain();
    Animator an(sk);
    const int A = an.AddState(Single("A", MakeConst(0.0f)));
    const int B = an.AddState(Single("B", MakeConst(kPi * 0.5f)));
    an.Play(A, 0.0f);
    an.Tick(1.0f / 60);
    an.Play(B, 1.0f);
    for (int i = 0; i < 30; ++i) an.Tick(1.0f / 60);        // 0.5 s
    const Quat r = an.CurrentPose()[1].r;
    CHECK_NEAR(2.0f * std::asin(r.z), kPi * 0.25f, 0.03f);   // ~45°
    for (int i = 0; i < 40; ++i) an.Tick(1.0f / 60);
    CHECK_NEAR(2.0f * std::asin(an.CurrentPose()[1].r.z), kPi * 0.5f, 1e-3f);
    CHECK(an.CurrentState() == B);
}

TEST(Animator_Blend1D_ByParameter)
{
    auto sk = MakeChain();
    Animator an(sk);
    AnimState loco; loco.name = "Loco";
    loco.entries = { { MakeConst(0.0f), 0.0f }, { MakeConst(0.4f), 2.0f }, { MakeConst(1.0f), 4.5f } };
    const int L = an.AddState(loco);
    an.Play(L, 0.0f);
    an.SetParameter(1.0f); an.Tick(1.0f / 60);                // pół drogi idle->walk
    CHECK_NEAR(2.0f * std::asin(an.CurrentPose()[1].r.z), 0.2f, 0.01f);
    an.SetParameter(3.25f); an.Tick(1.0f / 60);               // pół drogi walk->run
    CHECK_NEAR(2.0f * std::asin(an.CurrentPose()[1].r.z), 0.7f, 0.01f);
    an.SetParameter(9.0f); an.Tick(1.0f / 60);                // powyżej: clamp do run
    CHECK_NEAR(2.0f * std::asin(an.CurrentPose()[1].r.z), 1.0f, 0.01f);
}

TEST(Animator_NonLoopingFinishes)
{
    auto sk = MakeChain();
    Animator an(sk);
    const int S = an.AddState(Single("Once", MakeBend(1.0f, 0.5f, false), false));
    an.Play(S, 0.0f);
    for (int i = 0; i < 20; ++i) an.Tick(1.0f / 60);
    CHECK(!an.IsFinished());
    for (int i = 0; i < 20; ++i) an.Tick(1.0f / 60);
    CHECK(an.IsFinished());
}

TEST(Animator_LodSkipsEvaluationButKeepsTime)
{
    auto sk = MakeChain();
    Animator near(sk), far(sk);
    const int N = near.AddState(Single("Once", MakeBend(1.0f, 1.0f, false), false));
    const int F = far.AddState(Single("Once", MakeBend(1.0f, 1.0f, false), false));
    near.Play(N, 0.0f); far.Play(F, 0.0f);
    near.evaluationCount = far.evaluationCount = 0;
    int doneNear = -1, doneFar = -1;
    for (int i = 0; i < 80; ++i)
    {
        near.Tick(1.0f / 60, 3.0f);
        far.Tick(1.0f / 60, 100.0f);
        if (doneNear < 0 && near.IsFinished()) doneNear = i;
        if (doneFar < 0 && far.IsFinished()) doneFar = i;
    }
    CHECK(near.evaluationCount == 80);
    CHECK(far.evaluationCount <= 11);        // co 8 tick
    CHECK(doneNear == doneFar);              // czas płynie tak samo niezależnie od LOD
    // niewidoczny: zero ewaluacji
    Animator hidden(sk); hidden.Play(hidden.AddState(Single("A", MakeConst(0.5f))), 0.0f);
    hidden.evaluationCount = 0;
    for (int i = 0; i < 30; ++i) hidden.Tick(1.0f / 60, 1.0f, false);
    CHECK(hidden.evaluationCount == 0);
}

TEST(AnimDriver_MapsCharacterStates)
{
    auto sk = MakeChain();
    Animator an(sk);
    AnimStateNames n;
    const int idle = an.AddState(Single("Idle", MakeConst(0.0f)));
    AnimState loco; loco.name = "Locomotion"; loco.entries = { { MakeConst(0.1f), 0.0f }, { MakeConst(0.5f), 4.5f } };
    const int lo = an.AddState(loco);
    const int cidle = an.AddState(Single("CrouchIdle", MakeConst(0.2f)));
    const int jump = an.AddState(Single("Jump", MakeConst(0.3f)));
    const int fall = an.AddState(Single("Fall", MakeConst(0.4f)));
    const int land = an.AddState(Single("Land", MakeBend(0.2f, 0.3f, false), false));
    CharacterAnimDriver drv(an, n);

    eage::physics::CharacterState s; s.grounded = true;
    drv.Update(s); CHECK(an.CurrentState() == idle);
    s.velocity = { 0, 0, 3 }; drv.Update(s); CHECK(an.CurrentState() == lo);
    s.velocity = {}; s.crouched = true; drv.Update(s); CHECK(an.CurrentState() == cidle);
    s.crouched = false; s.grounded = false; s.velocity = { 0, 4, 0 }; drv.Update(s); CHECK(an.CurrentState() == jump);
    s.velocity = { 0, -4, 0 }; drv.Update(s); CHECK(an.CurrentState() == fall);
    s.grounded = true; s.justLanded = true; s.landingSpeed = 6.0f; s.velocity = {}; drv.Update(s); CHECK(an.CurrentState() == land);
    s.justLanded = false; drv.Update(s); CHECK(an.CurrentState() == land);      // nie przerywa lądowania
    for (int i = 0; i < 30; ++i) an.Tick(1.0f / 60);
    drv.Update(s); CHECK(an.CurrentState() == idle);                            // po zakończeniu wraca
}
