#include "CharacterController.h"
#include <cmath>

namespace eage::physics
{
    using namespace math;

    Vec3 MakeMoveDir(float strafe, float forward, float yaw)
    {
        const Vec3 f{ std::sin(yaw), 0.0f, std::cos(yaw) };
        const Vec3 r{ std::cos(yaw), 0.0f, -std::sin(yaw) };
        Vec3 d = r * strafe + f * forward;
        const float l = Length(d);
        return l > 1.0f ? d / l : d; // przekątna nie jest szybsza
    }

    CharacterController::CharacterController(IPhysicsWorld& w, const CharacterParams& p, const Vec3& feet)
        : m_world(w), m_p(p), m_walkableCos(std::cos(p.maxSlopeDeg * kDeg2Rad))
    {
        m_s.position = feet;
        m_s.height = p.standHeight;
    }

    void CharacterController::Teleport(const Vec3& feet)
    {
        m_s.position = feet; m_s.velocity = {}; m_s.grounded = false;
    }

    SweepHit CharacterController::Sweep(const Vec3& feet, const Vec3& delta) const
    {
        return m_world.SweepCapsule(Center(feet, m_s.height), Center(feet, m_s.height) + delta,
                                    m_p.radius, HalfSeg(m_s.height), m_p.collisionMask);
    }

    bool CharacterController::CanStand() const
    {
        // Kapsuła w pozycji stojącej nie może przenikać geometrii (margines 1 mm na szum numeryczny).
        const Vec3 pen = m_world.ComputePenetration(Center(m_s.position, m_p.standHeight), m_p.radius - 0.001f,
                                                    HalfSeg(m_p.standHeight), m_p.collisionMask);
        return LengthSq(pen) < 1e-8f;
    }

    void CharacterController::Update(const CharacterInput& in, float dt)
    {
        m_s.justLanded = false;
        m_s.justJumped = false;
        const bool wasGrounded = m_s.grounded;

        // --- kucanie ---
        if (in.crouchHeld && !m_s.crouched)
        {
            m_s.crouched = true;
            m_s.height = m_p.crouchHeight;
        }
        else if (!in.crouchHeld && m_s.crouched && CanStand())
        {
            m_s.crouched = false;
            m_s.height = m_p.standHeight;
        }

        // --- bufory skoku ---
        m_coyote = wasGrounded ? m_p.coyoteTime : std::max(0.0f, m_coyote - dt);
        m_jumpBuffer = in.jumpPressed ? m_p.jumpBufferTime : std::max(0.0f, m_jumpBuffer - dt);

        // --- prędkość pozioma ---
        const float speedCap = m_s.crouched ? m_p.crouchSpeed : (in.run ? m_p.runSpeed : m_p.walkSpeed);
        Vec3 wish = Horizontal(in.moveDirWorld);
        const float wl = Length(wish);
        if (wl > 1.0f) wish = wish / wl;
        const Vec3 target = wish * speedCap;
        Vec3 vh = Horizontal(m_s.velocity);
        const Vec3 diff = target - vh;
        const float dl = Length(diff);
        const float accel = wasGrounded ? (wl > 0.001f ? m_p.groundAccel : m_p.groundDecel) : m_p.airAccel;
        const float maxDelta = accel * dt;
        vh = (dl <= maxDelta || dl < 1e-6f) ? target : vh + diff * (maxDelta / dl);

        // --- skok / grawitacja ---
        float vy = m_s.velocity.y;
        if (m_jumpBuffer > 0.0f && m_coyote > 0.0f && !m_s.crouched)
        {
            vy = m_p.jumpSpeed;
            m_jumpBuffer = 0.0f; m_coyote = 0.0f;
            m_s.justJumped = true;
            m_s.grounded = false;
        }
        else if (!wasGrounded || vy > 0.0f)
        {
            vy = std::max(vy - m_p.gravity * dt, -m_p.maxFallSpeed);
        }
        else
        {
            vy = 0.0f;
        }

        // --- ruch poziomy (z krokami) ---
        const Vec3 before = m_s.position;
        const bool canStep = wasGrounded && !m_s.justJumped;
        MoveHorizontal(vh * dt, canStep);
        const Vec3 moved = Horizontal(m_s.position - before);
        const Vec3 expected = vh * dt;
        if (LengthSq(moved) < LengthSq(expected) - 1e-8f) vh = moved / dt; // zablokowany: zachowaj tylko realny ruch

        // --- ruch pionowy + przyklejanie do podłoża ---
        const float preVy = vy;
        m_s.velocity = { vh.x, vy, vh.z };
        MoveVertical(vy * dt, canStep);
        if (m_s.grounded && !wasGrounded && preVy < -0.5f)
        {
            m_s.justLanded = true;
            m_s.landingSpeed = -preVy;
        }

        Depenetrate();
    }

    void CharacterController::MoveHorizontal(Vec3 delta, bool allowStep)
    {
        Vec3 pos = m_s.position;
        Vec3 remaining = delta;
        Vec3 planes[3]; int np = 0;
        for (int it = 0; it < 4 && LengthSq(remaining) > 1e-10f; ++it)
        {
            const SweepHit h = Sweep(pos, remaining);
            if (!h.hit) { pos += remaining; remaining = {}; break; }

            pos += remaining * h.fraction;
            remaining = remaining * (1.0f - h.fraction);

            // Ściana / zbyt stroma powierzchnia => pionowa ściana (bez wypychania w górę).
            // Powierzchnia chodliwa (np. półkula kapsuły na krawędzi stopnia, rampa) => ślizg po prawdziwej
            // normalnej, dzięki czemu postać może "wtoczyć się" na niski próg; w dół sprowadza ją MoveVertical.
            Vec3 n = h.normal;
            if (n.y < m_walkableCos) { n.y = 0.0f; n = Normalize(n, { 0, 0, 0 }); }
            if (LengthSq(n) < 1e-8f) { continue; }

            if (allowStep && h.normal.y < m_walkableCos)
            {
                m_s.position = pos;
                if (TryStepUp(remaining)) { pos = m_s.position; remaining = {}; break; }
            }

            bool dup = false;
            for (int i = 0; i < np; ++i) if (Dot(planes[i], n) > 0.99f) dup = true;
            if (!dup && np < 3) planes[np++] = n;

            remaining -= n * Dot(remaining, n);              // ślizg po ścianie
            for (int i = 0; i < np; ++i)                      // narożnik: nie wchodź w poprzednie płaszczyzny
                if (Dot(remaining, planes[i]) < 0.0f) remaining -= planes[i] * Dot(remaining, planes[i]);
        }
        m_s.position = pos;
    }

    bool CharacterController::TryStepUp(const Vec3& remaining)
    {
        const Vec3 start = m_s.position;
        Vec3 pos = start;
        const Vec3 horiz = Horizontal(remaining);
        if (LengthSq(horiz) < 1e-10f) return false;

        // 1) w górę o stepHeight
        const SweepHit up = Sweep(pos, { 0, m_p.stepHeight, 0 });
        pos.y += m_p.stepHeight * (up.hit ? up.fraction : 1.0f);
        if (pos.y - start.y < 0.02f) return false;

        // 2) do przodu (co najmniej promień, by przejść krawędź stopnia)
        Vec3 fwd = horiz;
        const float minAdvance = m_p.radius * 0.6f;
        const float fl = Length(fwd);
        if (fl < minAdvance) fwd = fwd * (minAdvance / fl);
        const SweepHit fh = Sweep(pos, fwd);
        if (fh.hit && fh.fraction < 0.05f) return false; // nadal zablokowany
        pos += fwd * (fh.hit ? fh.fraction : 1.0f);

        // 3) w dół na stopień
        const SweepHit down = Sweep(pos, { 0, -(m_p.stepHeight + 0.02f), 0 });
        if (!down.hit || down.normal.y < m_walkableCos) return false;
        pos.y -= (m_p.stepHeight + 0.02f) * down.fraction;
        if (pos.y - start.y < 0.02f) return false; // to nie był stopień

        m_s.position = pos;
        return true;
    }

    void CharacterController::MoveVertical(float dy, bool wasGroundedAndNotJumping)
    {
        Vec3 pos = m_s.position;
        m_s.grounded = false;
        const bool rising = dy > 0.0f;

        if (rising)
        {
            const SweepHit h = Sweep(pos, { 0, dy, 0 });
            pos.y += dy * (h.hit ? h.fraction : 1.0f);
            if (h.hit) m_s.velocity.y = 0.0f; // uderzenie głową w sufit
        }
        else
        {
            // Przy staniu na ziemi szukamy podłoża na dystansie stepHeight (zejście ze schodów, nierówności).
            const float probe = wasGroundedAndNotJumping ? std::max(-dy, m_p.stepHeight) : -dy;
            const float dist = std::max(probe, 0.002f);
            SweepHit h = Sweep(pos, { 0, -dist, 0 });
            bool ground = h.hit && h.normal.y >= m_walkableCos;
            if (!ground && wasGroundedAndNotJumping)
            {
                // Półkula kapsuły może zahaczyć o pionową krawędź wyższego stopnia (normalna niechodliwa),
                // choć środek stoi nad podłożem. Wąska sonda w osi kapsuły (to samo dno) znajduje to podłoże.
                const float r2 = 0.05f;
                const Vec3 c0 = Center(pos, m_s.height);
                const SweepHit n = m_world.SweepCapsule(c0, c0 + Vec3{ 0, -dist, 0 }, r2,
                                                        HalfSeg(m_s.height) + (m_p.radius - r2), m_p.collisionMask);
                if (n.hit && n.normal.y >= m_walkableCos) { h = n; ground = true; }
            }
            if (ground)
            {
                pos.y -= dist * h.fraction;
                m_s.grounded = true;
                m_s.groundNormal = h.normal;
                m_s.velocity.y = 0.0f;
            }
            else
            {
                // swobodny spadek; przy zbyt stromej powierzchni resztę rozwiąże Depenetrate()
                pos.y += (h.hit && h.normal.y < m_walkableCos) ? dy * h.fraction : dy;
            }
        }
        m_s.position = pos;
    }

    void CharacterController::Depenetrate()
    {
        for (int i = 0; i < 4; ++i)
        {
            const Vec3 push = m_world.ComputePenetration(Center(m_s.position, m_s.height), m_p.radius,
                                                         HalfSeg(m_s.height), m_p.collisionMask);
            if (LengthSq(push) < 1e-10f) break;
            m_s.position += push;
        }
    }
}
