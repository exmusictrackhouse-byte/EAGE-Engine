#pragma once
// Kinematyczny kontroler postaci: kapsuła, collide-and-slide, schodki, kucanie, skok.
// Pozycja = stopy postaci (środek podstawy kapsuły). Działa na IPhysicsWorld (zapytania sweep),
// więc nie jest zależny od Bullet ani od GPU. Wołać Update() ze stałym krokiem (FixedStepper).
#include "PhysicsWorld.h"

namespace eage::physics
{
    struct CharacterParams
    {
        float radius          = 0.30f;
        float standHeight     = 1.80f;  // pełna wysokość kapsuły
        float crouchHeight    = 1.20f;
        float walkSpeed       = 2.0f;   // m/s
        float runSpeed        = 4.5f;
        float crouchSpeed     = 1.2f;
        float groundAccel     = 40.0f;  // m/s^2
        float groundDecel     = 50.0f;
        float airAccel        = 8.0f;
        float gravity         = 14.0f;  // m/s^2 (większa niż 9.81: lepsze "czucie" skoku)
        float jumpSpeed       = 5.0f;   // m/s => wysokość = v^2/(2g) ~ 0.89 m
        float maxFallSpeed    = 40.0f;
        float stepHeight      = 0.35f;  // maks. wysokość stopnia
        float maxSlopeDeg     = 50.0f;  // maks. nachylenie "chodliwe"
        float coyoteTime      = 0.10f;  // skok chwilę po zejściu z krawędzi
        float jumpBufferTime  = 0.10f;  // skok chwilę przed lądowaniem
        uint32_t collisionMask = kWorldMask;
    };

    struct CharacterInput
    {
        Vec3 moveDirWorld{};   // kierunek ruchu w XZ, długość 0..1 (patrz MakeMoveDir)
        bool run          = false;
        bool crouchHeld   = false;
        bool jumpPressed  = false; // zbocze (jedna klatka)
    };

    // Kierunek ruchu względem yaw kamery: forward = (sin yaw, 0, cos yaw), right = (cos yaw, 0, -sin yaw).
    // (lewoskrętny układ DirectX, Z do przodu). Przy innej orientacji zmień TYLKO tę funkcję.
    Vec3 MakeMoveDir(float strafe, float forward, float yawRad);

    struct CharacterState
    {
        Vec3  position{};      // stopy
        Vec3  velocity{};
        Vec3  groundNormal{ 0, 1, 0 };
        bool  grounded = false;
        bool  crouched = false;
        bool  justLanded = false;  // true w klatce lądowania
        bool  justJumped = false;
        float landingSpeed = 0.0f; // prędkość pionowa tuż przed lądowaniem (>0)
        float height = 1.8f;
    };

    class CharacterController
    {
    public:
        CharacterController(IPhysicsWorld& world, const CharacterParams& params, const Vec3& feetPosition);

        void Update(const CharacterInput& in, float dt);
        void Teleport(const Vec3& feet);

        const CharacterState&  State() const { return m_s; }
        const CharacterParams& Params() const { return m_p; }
        Vec3 EyePosition() const { return m_s.position + Vec3{ 0, m_s.height * 0.92f, 0 }; }
        float HorizontalSpeed() const { return math::Length(math::Horizontal(m_s.velocity)); }

    private:
        Vec3 Center(const Vec3& feet, float height) const { return feet + Vec3{ 0, height * 0.5f, 0 }; }
        float HalfSeg(float height) const { return std::max(0.0f, height * 0.5f - m_p.radius); }
        SweepHit Sweep(const Vec3& feet, const Vec3& delta) const;
        bool CanStand() const;
        void MoveHorizontal(Vec3 delta, bool allowStep);
        bool TryStepUp(const Vec3& remaining);
        void MoveVertical(float dy, bool wasGrounded);
        void Depenetrate();

        IPhysicsWorld&  m_world;
        CharacterParams m_p;
        CharacterState  m_s;
        float m_coyote = 0.0f, m_jumpBuffer = 0.0f;
        float m_walkableCos;
    };
}
