#include "Animator.h"
#include <algorithm>
#include <cmath>

namespace eage::anim
{
    using namespace math;

    Animator::Animator(std::shared_ptr<const Skeleton> s) : m_skel(std::move(s))
    {
        m_pose = m_skel->bindPose;
        ComputeGlobals(*m_skel, m_pose, m_global);
        ComputeSkinMatrices(*m_skel, m_global, m_skin);
    }

    int Animator::AddState(const AnimState& s)
    {
        m_states.push_back(s);
        auto& e = m_states.back().entries;
        std::sort(e.begin(), e.end(), [](const BlendEntry& a, const BlendEntry& b) { return a.threshold < b.threshold; });
        return static_cast<int>(m_states.size()) - 1;
    }
    int Animator::FindState(const std::string& n) const
    {
        for (size_t i = 0; i < m_states.size(); ++i) if (m_states[i].name == n) return static_cast<int>(i);
        return -1;
    }

    void Animator::Play(int state, float fade, bool restart)
    {
        if (state < 0 || state >= static_cast<int>(m_states.size())) return;
        if (!m_active.empty() && m_active.back().state == state && !restart) return;
        if (m_active.empty() || fade <= 1e-4f)
        {
            m_active.clear();
            m_active.push_back({ state, 0.0f, 1.0f, false });
        }
        else
        {
            m_active.push_back({ state, 0.0f, 0.0f, false });
            m_fadeRate = 1.0f / fade;
            if (m_active.size() > 3) m_active.erase(m_active.begin()); // ogranicz stos przejść
        }
        m_dirty = true;
    }

    bool Animator::IsFinished() const { return !m_active.empty() && m_active.back().finished; }

    float Animator::StateDuration(const AnimState& s) const
    {
        const auto& e = s.entries;
        if (e.empty()) return 1.0f;
        if (e.size() == 1 || m_param <= e.front().threshold) return e.front().clip->duration;
        if (m_param >= e.back().threshold) return e.back().clip->duration;
        size_t hi = 1;
        while (hi < e.size() && e[hi].threshold < m_param) ++hi;
        const float f = (m_param - e[hi - 1].threshold) / std::max(1e-6f, e[hi].threshold - e[hi - 1].threshold);
        return Lerp(e[hi - 1].clip->duration, e[hi].clip->duration, f);
    }

    void Animator::EvaluateState(const Active& a, Pose& out)
    {
        const AnimState& s = m_states[a.state];
        const auto& e = s.entries;
        if (e.empty()) { out = m_skel->bindPose; return; }
        const float dur = std::max(1e-4f, StateDuration(s));
        const float phase = s.loop ? std::fmod(a.time / dur, 1.0f) : Clamp(a.time / dur, 0.0f, 1.0f);
        auto sampleAt = [&](const BlendEntry& be, Pose& o) { SampleClip(*m_skel, *be.clip, phase * be.clip->duration, o); };
        if (e.size() == 1 || m_param <= e.front().threshold) { sampleAt(e.front(), out); return; }
        if (m_param >= e.back().threshold) { sampleAt(e.back(), out); return; }
        size_t hi = 1;
        while (hi < e.size() && e[hi].threshold < m_param) ++hi;
        const float f = (m_param - e[hi - 1].threshold) / std::max(1e-6f, e[hi].threshold - e[hi - 1].threshold);
        sampleAt(e[hi - 1], m_scratchA);   // wspólna faza => nogi zsynchronizowane między chodem a biegiem
        sampleAt(e[hi], m_scratchB);
        BlendPoses(m_scratchA, m_scratchB, f, out);
    }

    bool Animator::Tick(float dt, float distance, bool visible)
    {
        // czas płynie zawsze
        for (auto& a : m_active)
        {
            const AnimState& s = m_states[a.state];
            const float dur = std::max(1e-4f, StateDuration(s));
            a.time += dt;
            if (!s.loop && a.time >= dur) { a.time = dur; a.finished = true; }
        }
        // wagi przejść
        if (m_active.size() > 1)
        {
            Active& target = m_active.back();
            target.weight = std::min(1.0f, target.weight + m_fadeRate * dt);
            if (target.weight >= 1.0f) m_active.erase(m_active.begin(), m_active.end() - 1);
        }

        m_pendingDt += dt;
        if (!visible) return false;
        const int interval = lod.Interval(distance);
        if (++m_tickCounter < interval && !m_dirty) return false;
        m_tickCounter = 0;
        m_pendingDt = 0.0f;
        m_dirty = false;

        // Ewaluacja: bazowy (najstarszy) stan, potem kolejne nakładane wagą (nlerp w łańcuchu).
        EvaluateState(m_active.front(), m_pose);
        Pose tmp;
        for (size_t i = 1; i < m_active.size(); ++i)
        {
            EvaluateState(m_active[i], tmp);
            BlendPoses(m_pose, tmp, m_active[i].weight, m_pose);
        }
        ComputeGlobals(*m_skel, m_pose, m_global);
        ComputeSkinMatrices(*m_skel, m_global, m_skin);
        ++evaluationCount;
        return true;
    }
}
