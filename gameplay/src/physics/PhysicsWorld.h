#pragma once
// Interfejs świata fizyki. Cała logika gry (kontroler, kamera, interakcje, nawigacja NPC) używa
// WYŁĄCZNIE tego interfejsu - działa więc tak samo na backendzie Bullet i referencyjnym (SimpleWorld).
#include "MathTypes.h"
#include <cstdint>

namespace eage::physics
{
    using math::Quat;
    using math::Vec3;

    using BodyId = uint32_t;
    constexpr BodyId kInvalidBody = 0;

    enum Layer : uint32_t
    {
        LayerStatic    = 1u << 0, // podłogi, ściany, schody
        LayerDoor      = 1u << 1,
        LayerItem      = 1u << 2, // przedmioty
        LayerCharacter = 1u << 3, // inne postacie
        LayerAll       = 0xFFFFu
    };
    constexpr uint32_t kWorldMask = LayerStatic | LayerDoor; // co blokuje ruch postaci i kamerę

    struct RayHit
    {
        bool   hit      = false;
        float  fraction = 1.0f; // 0..1 wzdłuż odcinka from->to
        Vec3   point{};
        Vec3   normal{ 0, 1, 0 };
        BodyId body = kInvalidBody;
    };

    struct SweepHit
    {
        bool   hit      = false;
        float  fraction = 1.0f; // ułamek ruchu do pierwszego kontaktu
        Vec3   normal{ 0, 1, 0 };
        Vec3   point{};
        BodyId body = kInvalidBody;
    };

    // Kapsuła pionowa: środek, promień, połowa odcinka walcowego. Kula = halfSegment 0.
    // Wysokość całkowita = 2 * (halfSegment + radius).
    class IPhysicsWorld
    {
    public:
        virtual ~IPhysicsWorld() = default;

        virtual BodyId AddStaticBox(const Vec3& center, const Vec3& halfExtents, uint32_t layer = LayerStatic) = 0;
        // Dynamiczna skrzynka (przedmiot). Backend referencyjny: tylko grawitacja i spoczynek, bez obrotów.
        virtual BodyId AddDynamicBox(const Vec3& center, const Vec3& halfExtents, float mass,
                                     uint32_t layer = LayerItem) = 0;
        virtual void   RemoveBody(BodyId id) = 0;
        virtual void   SetEnabled(BodyId id, bool enabled) = 0;
        // Zmiana położenia/rozmiaru bryły statycznej (drzwi: stan zamknięte/otwarte).
        virtual void   SetBoxShape(BodyId id, const Vec3& center, const Vec3& halfExtents) = 0;
        virtual bool   GetBodyPose(BodyId id, Vec3& center, Quat& rotation) const = 0;
        virtual void   SetUserData(BodyId id, uint64_t data) = 0;
        virtual uint64_t GetUserData(BodyId id) const = 0;

        virtual void   Step(float fixedDt) = 0;

        virtual RayHit   Raycast(const Vec3& from, const Vec3& to, uint32_t mask = LayerAll) const = 0;
        virtual SweepHit SweepCapsule(const Vec3& from, const Vec3& to, float radius, float halfSegment,
                                      uint32_t mask = kWorldMask) const = 0;
        // Wektor wypchnięcia (najgłębsza penetracja); zero = brak przenikania.
        virtual Vec3     ComputePenetration(const Vec3& center, float radius, float halfSegment,
                                            uint32_t mask = kWorldMask) const = 0;
    };

    // Stały krok symulacji niezależny od FPS. Użycie:
    //   stepper.Advance(frameDt, [&](float dt){ ...tick... });  alpha = stepper.Alpha() do interpolacji renderu.
    class FixedStepper
    {
    public:
        explicit FixedStepper(float step = 1.0f / 60.0f, int maxStepsPerFrame = 5)
            : m_step(step), m_maxSteps(maxStepsPerFrame) {}

        template <class Fn>
        int Advance(float frameDt, Fn&& tick)
        {
            m_accum += std::min(frameDt, 0.25f); // ochrona przed "spiralą śmierci" po zacięciu
            int n = 0;
            while (m_accum >= m_step && n < m_maxSteps)
            {
                tick(m_step);
                m_accum -= m_step;
                ++n;
            }
            if (n == m_maxSteps && m_accum >= m_step) m_accum = 0.0f; // odrzuć zaległości
            return n;
        }
        float Alpha() const { return m_accum / m_step; }
        float Step() const { return m_step; }

    private:
        float m_step;
        int   m_maxSteps;
        float m_accum = 0.0f;
    };
}
