#pragma once
// Mapuje stan kontrolera postaci na stany animatora (idle / chód-bieg blend / kucanie / skok / spadanie / lądowanie).
// Nazwy stanów to kontrakt z modelem: dodaj do Animatora stany o nazwach z AnimStateNames.
#include "../physics/CharacterController.h"
#include "Animator.h"

namespace eage::anim
{
    struct AnimStateNames
    {
        std::string idle = "Idle", locomotion = "Locomotion" /* blend 1D po prędkości */,
                    crouchIdle = "CrouchIdle", crouchMove = "CrouchMove",
                    jump = "Jump", fall = "Fall", land = "Land";
    };

    class CharacterAnimDriver
    {
    public:
        CharacterAnimDriver(Animator& a, const AnimStateNames& n = {}) : m_anim(a), m_n(n) { Resolve(); }
        // Wołać co tick po CharacterController::Update.
        void Update(const physics::CharacterState& s);
    private:
        void Resolve();
        void Go(int st, float fade) { if (st >= 0) m_anim.Play(st, fade); }
        Animator& m_anim;
        AnimStateNames m_n;
        int m_idle = -1, m_loco = -1, m_cIdle = -1, m_cMove = -1, m_jump = -1, m_fall = -1, m_land = -1;
    };
}
