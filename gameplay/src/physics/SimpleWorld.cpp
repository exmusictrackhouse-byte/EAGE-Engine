#include "SimpleWorld.h"
#include <cmath>
#include <algorithm>
#include <limits>

namespace eage::physics
{
    namespace
    {
        constexpr float kContactEps = 0.0005f;

        struct Closest { float dist; Vec3 n; bool inside; };

        // Odległość odcinka pionowego kapsuły (rdzeń) od AABB. n = kierunek od pudełka do kapsuły.
        Closest SegmentBoxDistance(const Vec3& p, float hs, const Vec3& bc, const Vec3& bh)
        {
            const Vec3 bmin = bc - bh, bmax = bc + bh;
            const float cx = math::Clamp(p.x, bmin.x, bmax.x);
            const float cz = math::Clamp(p.z, bmin.z, bmax.z);
            const float segLo = p.y - hs, segHi = p.y + hs;
            float dy = 0.0f;
            if (segLo > bmax.y)      dy = segLo - bmax.y;   // kapsuła nad pudełkiem
            else if (segHi < bmin.y) dy = segHi - bmin.y;   // pod pudełkiem (ujemne)
            const Vec3 d{ p.x - cx, dy, p.z - cz };
            const float l = math::Length(d);
            if (l > 1e-7f) return { l, d / l, false };

            // rdzeń kapsuły wewnątrz pudełka: wypchnij najkrótszą osią
            float best = std::numeric_limits<float>::max();
            Vec3 n{ 0, 1, 0 };
            auto test = [&](float pen, const Vec3& dir) { if (pen < best) { best = pen; n = dir; } };
            test(bmax.x - p.x, { 1, 0, 0 });  test(p.x - bmin.x, { -1, 0, 0 });
            test(bmax.z - p.z, { 0, 0, 1 });  test(p.z - bmin.z, { 0, 0, -1 });
            test(bmax.y - segLo, { 0, 1, 0 }); test(segHi - bmin.y, { 0, -1, 0 });
            return { -best, n, true };
        }
    }

    BodyId SimpleWorld::Add(const Body& b)
    {
        ++m_aliveCount;
        if (!m_free.empty())
        {
            const uint32_t slot = m_free.back(); m_free.pop_back();
            m_bodies[slot] = b;
            return slot + 1;
        }
        m_bodies.push_back(b);
        return static_cast<BodyId>(m_bodies.size());
    }

    BodyId SimpleWorld::AddStaticBox(const Vec3& c, const Vec3& h, uint32_t layer)
    {
        Body b; b.c = c; b.h = h; b.layer = layer; b.alive = true; b.dynamic = false;
        return Add(b);
    }
    BodyId SimpleWorld::AddDynamicBox(const Vec3& c, const Vec3& h, float, uint32_t layer)
    {
        Body b; b.c = c; b.h = h; b.layer = layer; b.alive = true; b.dynamic = true;
        return Add(b);
    }
    void SimpleWorld::RemoveBody(BodyId id)
    {
        if (Body* b = Get(id)) { b->alive = false; m_free.push_back(id - 1); --m_aliveCount; }
    }
    void SimpleWorld::SetEnabled(BodyId id, bool e) { if (Body* b = Get(id)) b->enabled = e; }
    void SimpleWorld::SetBoxShape(BodyId id, const Vec3& c, const Vec3& h) { if (Body* b = Get(id)) { b->c = c; b->h = h; } }
    bool SimpleWorld::GetBodyPose(BodyId id, Vec3& c, Quat& r) const
    {
        const Body* b = Get(id);
        if (!b) return false;
        c = b->c; r = Quat{};
        return true;
    }
    void SimpleWorld::SetUserData(BodyId id, uint64_t d) { if (Body* b = Get(id)) b->user = d; }
    uint64_t SimpleWorld::GetUserData(BodyId id) const { const Body* b = Get(id); return b ? b->user : 0; }

    void SimpleWorld::Step(float dt)
    {
        // Uproszczona dynamika: spadanie osią Y i spoczynek na pudełkach statycznych. Bez obrotów i tarcia.
        for (auto& b : m_bodies)
        {
            if (!b.alive || !b.dynamic || !b.enabled) continue;
            b.vel.y -= gravity * dt;
            float ny = b.c.y + b.vel.y * dt;
            for (const auto& s : m_bodies)
            {
                if (!s.alive || s.dynamic || !s.enabled) continue;
                const bool overlapXZ = std::fabs(b.c.x - s.c.x) < b.h.x + s.h.x && std::fabs(b.c.z - s.c.z) < b.h.z + s.h.z;
                if (!overlapXZ) continue;
                const float top = s.c.y + s.h.y;
                if (b.c.y - b.h.y >= top - 1e-4f && ny - b.h.y < top)
                {
                    ny = top + b.h.y;
                    b.vel.y = 0.0f;
                }
            }
            b.c.y = ny;
        }
    }

    RayHit SimpleWorld::Raycast(const Vec3& from, const Vec3& to, uint32_t mask) const
    {
        RayHit best;
        const Vec3 d = to - from;
        for (size_t i = 0; i < m_bodies.size(); ++i)
        {
            const Body& b = m_bodies[i];
            if (!b.alive || !b.enabled || !(b.layer & mask)) continue;
            const Vec3 bmin = b.c - b.h, bmax = b.c + b.h;
            float t0 = 0.0f, t1 = 1.0f;
            Vec3 n{ 0, 1, 0 };
            bool ok = true;
            const float o[3] = { from.x, from.y, from.z }, dd[3] = { d.x, d.y, d.z };
            const float lo[3] = { bmin.x, bmin.y, bmin.z }, hi[3] = { bmax.x, bmax.y, bmax.z };
            for (int a = 0; a < 3 && ok; ++a)
            {
                if (std::fabs(dd[a]) < 1e-9f)
                {
                    if (o[a] < lo[a] || o[a] > hi[a]) ok = false;
                    continue;
                }
                float ta = (lo[a] - o[a]) / dd[a], tb = (hi[a] - o[a]) / dd[a];
                float sign = -1.0f; // wejście przez ścianę "lo" => normalna -oś
                if (ta > tb) { std::swap(ta, tb); sign = 1.0f; }
                if (ta > t0)
                {
                    t0 = ta;
                    n = { 0, 0, 0 };
                    (a == 0 ? n.x : a == 1 ? n.y : n.z) = sign;
                }
                t1 = std::min(t1, tb);
                if (t0 > t1) ok = false;
            }
            if (ok && t0 < best.fraction)
            {
                best.hit = true; best.fraction = t0; best.normal = n;
                best.point = from + d * t0; best.body = static_cast<BodyId>(i + 1);
            }
        }
        return best;
    }

    SweepHit SimpleWorld::SweepCapsule(const Vec3& from, const Vec3& to, float radius, float hs, uint32_t mask) const
    {
        SweepHit best;
        const Vec3 move = to - from;
        const float L = math::Length(move);
        const float pad = radius + kContactEps;
        const Vec3 lo{std::min(from.x,to.x)-pad,std::min(from.y,to.y)-hs-pad,std::min(from.z,to.z)-pad};
        const Vec3 hi{std::max(from.x,to.x)+pad,std::max(from.y,to.y)+hs+pad,std::max(from.z,to.z)+pad};
        for (size_t i = 0; i < m_bodies.size(); ++i)
        {
            const Body& b = m_bodies[i];
            if (!b.alive || !b.enabled || !(b.layer & mask)) continue;

            if (b.c.x+b.h.x < lo.x || b.c.x-b.h.x > hi.x ||
                b.c.y+b.h.y < lo.y || b.c.y-b.h.y > hi.y ||
                b.c.z+b.h.z < lo.z || b.c.z-b.h.z > hi.z) continue;
            float t = 0.0f;
            for (int iter = 0; iter < 48; ++iter)
            {
                const Vec3 p = from + move * t;
                const Closest c = SegmentBoxDistance(p, hs, b.c, b.h);
                const float gap = c.dist - radius;
                const float closing = L > 0.0f ? -math::Dot(c.n, move) : 0.0f; // m na pełny ruch
                if (gap <= kContactEps)
                {
                    // Styk/penetracja: kontakt tylko jeśli zbliżamy się do powierzchni (ruch równoległy/od - ignoruj)
                    if (closing > 1e-6f * std::max(L, 1.0f) || c.inside)
                    {
                        if (t < best.fraction)
                        {
                            best.hit = true; best.fraction = t; best.normal = c.n;
                            best.point = p - c.n * radius; best.body = static_cast<BodyId>(i + 1);
                        }
                    }
                    break;
                }
                if (closing <= 1e-9f) break; // nie zbliża się: wypukłość => nigdy nie trafi
                t += gap / closing;
                if (t >= 1.0f || t >= best.fraction) break;
            }
        }
        return best;
    }

    Vec3 SimpleWorld::ComputePenetration(const Vec3& center, float radius, float hs, uint32_t mask) const
    {
        Vec3 best{}; float bestDepth = 0.0f;
        for (const auto& b : m_bodies)
        {
            if (!b.alive || !b.enabled || !(b.layer & mask)) continue;
            if (std::fabs(center.x-b.c.x)>b.h.x+radius+kContactEps ||
                std::fabs(center.y-b.c.y)>b.h.y+hs+radius+kContactEps ||
                std::fabs(center.z-b.c.z)>b.h.z+radius+kContactEps) continue;
            const Closest c = SegmentBoxDistance(center, hs, b.c, b.h);
            const float depth = radius - c.dist; // dla inside: dist ujemny => depth > radius
            if (depth > 1e-5f && depth > bestDepth) { bestDepth = depth; best = c.n * depth; }
        }
        return best;
    }
}
