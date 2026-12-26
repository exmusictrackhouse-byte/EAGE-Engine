#pragma once
// Animator: stany (pojedynczy klip lub blend 1D po parametrze, np. prędkość), płynne przejścia (crossfade),
// harmonogram aktualizacji zależny od odległości (LOD) i flaga "pose zmieniona" (nie wysyłaj bonów, gdy nic się nie zmieniło).
#include "Skeleton.h"

namespace eage::anim
{
    struct BlendEntry { std::shared_ptr<const AnimationClip> clip; float threshold = 0.0f; };

    struct AnimState
    {
        std::string name;
        std::vector<BlendEntry> entries; // posortowane rosnąco po threshold; 1 wpis = zwykły klip
        bool loop = true;
    };

    // Ile kroków pomijamy zależnie od odległości od kamery. Czas animacji ZAWSZE płynie z pełnym dt
    // (pomijana jest tylko kosztowna ewaluacja), więc tempo animacji nie zależy od LOD.
    struct AnimLodPolicy
    {
        float near1 = 12.0f;  // < near1: co 1 tick
        float near2 = 25.0f;  // < near2: co 2 tick
        float far   = 45.0f;  // < far: co 4 ticki; dalej: co 8
        int Interval(float distance) const
        {
            return distance < near1 ? 1 : distance < near2 ? 2 : distance < far ? 4 : 8;
        }
    };

    class Animator
    {
    public:
        explicit Animator(std::shared_ptr<const Skeleton> skeleton);

        int  AddState(const AnimState& s);
        int  FindState(const std::string& name) const;
        void SetParameter(float v) { m_param = v; }         // np. prędkość pozioma dla blendu 1D
        void Play(int state, float fadeSeconds, bool restart = false);
        int  CurrentState() const { return m_active.empty() ? -1 : m_active.back().state; }
        bool IsFinished() const; // aktualny stan nieloopowany doszedł do końca

        // Wołać co tick. distance = odległość do kamery; visible=false => tylko czas, bez ewaluacji.
        // Zwraca true, gdy macierze skinningu zostały przeliczone w tym ticku.
        bool Tick(float dt, float distanceToCamera = 0.0f, bool visible = true);

        const std::vector<Mat4>& SkinMatrices() const { return m_skin; }
        const std::vector<Mat4>& GlobalMatrices() const { return m_global; }
        const Pose& CurrentPose() const { return m_pose; }
        const Skeleton& GetSkeleton() const { return *m_skel; }
        AnimLodPolicy lod;
        uint64_t evaluationCount = 0; // do testów/profilowania

    private:
        struct Active { int state = -1; float time = 0.0f; float weight = 0.0f; bool finished = false; };
        void EvaluateState(const Active& a, Pose& out);
        float StateDuration(const AnimState& s) const;

        std::shared_ptr<const Skeleton> m_skel;
        std::vector<AnimState> m_states;
        std::vector<Active> m_active;   // ostatni = docelowy
        float m_fadeRate = 0.0f;
        float m_param = 0.0f;
        int   m_tickCounter = 0;
        float m_pendingDt = 0.0f;
        Pose  m_pose, m_scratchA, m_scratchB;
        std::vector<Mat4> m_global, m_skin;
        bool  m_dirty = true;
    };
}
