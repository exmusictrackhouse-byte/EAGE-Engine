#include "Skeleton.h"
#include <algorithm>

namespace eage::anim
{
    using namespace math;

    void ComputeGlobals(const Skeleton& skel, const Pose& pose, std::vector<Mat4>& g)
    {
        const size_t n = skel.JointCount();
        g.resize(n);
        for (size_t i = 0; i < n; ++i)
        {
            const Mat4 local = ComposeTRS(pose[i].t, pose[i].r, pose[i].s);
            g[i] = skel.parents[i] >= 0 ? local * g[skel.parents[i]] : local;
        }
    }

    void Skeleton::Finalize()
    {
        std::vector<Mat4> g;
        ComputeGlobals(*this, bindPose, g);
        inverseBind.resize(g.size());
        for (size_t i = 0; i < g.size(); ++i) inverseBind[i] = InverseAffine(g[i]);
    }

    bool Skeleton::Valid() const
    {
        const size_t n = names.size();
        if (parents.size() != n || bindPose.size() != n || inverseBind.size() != n || n > kMaxBones) return false;
        for (size_t i = 0; i < n; ++i) if (parents[i] >= static_cast<int>(i)) return false;
        return true;
    }

    namespace
    {
        // Indeks klucza: największy i, że times[i] <= t. Binary search (klipy mają setki kluczy).
        template <class T>
        bool Eval(const Track<T>& tr, float t, T& out, T (*lerp)(const T&, const T&, float))
        {
            if (tr.times.empty()) return false;
            if (t <= tr.times.front() || tr.times.size() == 1) { out = tr.values.front(); return true; }
            if (t >= tr.times.back()) { out = tr.values.back(); return true; }
            const size_t hi = std::upper_bound(tr.times.begin(), tr.times.end(), t) - tr.times.begin();
            const size_t lo = hi - 1;
            const float span = tr.times[hi] - tr.times[lo];
            const float f = span > 1e-8f ? (t - tr.times[lo]) / span : 0.0f;
            out = lerp(tr.values[lo], tr.values[hi], f);
            return true;
        }
        Vec3 LerpV(const Vec3& a, const Vec3& b, float f) { return math::Lerp(a, b, f); }
        Quat LerpQ(const Quat& a, const Quat& b, float f) { return math::Nlerp(a, b, f); }
    }

    void SampleClip(const Skeleton& skel, const AnimationClip& clip, float time, Pose& out)
    {
        out = skel.bindPose;
        float t = time;
        if (clip.duration > 1e-6f)
            t = clip.loop ? std::fmod(std::max(time, 0.0f), clip.duration) : Clamp(time, 0.0f, clip.duration);
        const size_t n = std::min(out.size(), clip.tracks.size());
        for (size_t i = 0; i < n; ++i)
        {
            const JointTrack& tr = clip.tracks[i];
            Eval<Vec3>(tr.pos, t, out[i].t, LerpV);
            Eval<Quat>(tr.rot, t, out[i].r, LerpQ);
            Eval<Vec3>(tr.scl, t, out[i].s, LerpV);
        }
    }

    void BlendPoses(const Pose& a, const Pose& b, float w, Pose& out)
    {
        out.resize(a.size());
        for (size_t i = 0; i < a.size(); ++i)
        {
            out[i].t = Lerp(a[i].t, b[i].t, w);
            out[i].r = Nlerp(a[i].r, b[i].r, w);
            out[i].s = Lerp(a[i].s, b[i].s, w);
        }
    }

    void ComputeSkinMatrices(const Skeleton& skel, const std::vector<Mat4>& g, std::vector<Mat4>& out)
    {
        out.resize(g.size());
        for (size_t i = 0; i < g.size(); ++i) out[i] = skel.inverseBind[i] * g[i];
    }
}
