#pragma once
// Kamera trzecioosobowa (zza ramienia) z kolizją: sweep kuli od punktu obrotu do pożądanej pozycji.
#include "PhysicsWorld.h"

namespace eage::physics
{
    struct CameraParams
    {
        float distance      = 3.0f;   // pożądany dystans od punktu obrotu
        float minDistance   = 0.35f;
        float maxDistance   = 6.0f;
        float shoulderX     = 0.45f;  // przesunięcie w prawo (m); 0 = kamera za plecami
        float pivotHeight   = 1.55f;  // wysokość punktu obrotu nad stopami
        float probeRadius   = 0.25f;  // >= połowa przekątnej near-plane, inaczej widać geometrię od środka
        float minPitchDeg   = -60.0f; // pitch > 0 = patrzenie w dół
        float maxPitchDeg   = 75.0f;
        float recoverSpeed  = 6.0f;   // jak szybko kamera wraca na dystans po ustąpieniu przeszkody (1/s)
        uint32_t mask       = kWorldMask;
    };

    struct CameraView
    {
        Vec3  position{};
        Vec3  target{};      // punkt, na który patrzy kamera (pivot)
        Vec3  forward{ 0, 0, 1 };
        float yaw = 0, pitch = 0;
        float currentDistance = 3.0f;
        bool  obstructed = false;
    };

    class CameraTPP
    {
    public:
        explicit CameraTPP(const CameraParams& p = {}) : m_p(p) { m_view.currentDistance = p.distance; }

        // dYaw/dPitch w radianach (mysz). Pitch jest ograniczany.
        void AddLook(float dYaw, float dPitch);
        void SetYaw(float yaw) { m_view.yaw = yaw; }
        void Zoom(float delta);
        // Wołać po aktualizacji postaci (ze stałym krokiem lub per klatka z dt klatki).
        void Update(const IPhysicsWorld& world, const Vec3& characterFeet, float dt);

        const CameraView& View() const { return m_view; }
        CameraParams& Params() { return m_p; }
        float Yaw() const { return m_view.yaw; }

    private:
        CameraParams m_p;
        CameraView   m_view;
        bool         m_first = true;
    };
}
