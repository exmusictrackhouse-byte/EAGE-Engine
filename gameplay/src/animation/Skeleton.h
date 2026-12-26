#pragma once
// Dane animacji szkieletowej. Brak zależności od renderera i fizyki (tylko MathTypes).
// Konwencja macierzy: jak w MathTypes (wektory wierszowe). Macierze skinningu można skopiować memcpy do
// tablicy XMFLOAT4X4 i wysłać do cbuffer BEZ transpozycji, jeśli shader używa mul(v, M) (patrz SkinnedVS.hlsl).
#include "../physics/MathTypes.h"
#include <memory>
#include <string>
#include <vector>

namespace eage::anim
{
    using math::Mat4;
    using math::Quat;
    using math::Vec3;

    constexpr size_t kMaxBones = 64; // limit cbuffera w proponowanym shaderze (64 * 64 B = 4 KB)

    struct JointTransform
    {
        Vec3 t{};
        Quat r{};
        Vec3 s{ 1, 1, 1 };
    };
    using Pose = std::vector<JointTransform>;

    struct Skeleton
    {
        std::vector<std::string> names;
        std::vector<int>         parents;      // parents[i] < i (kolejność topologiczna) lub -1
        std::vector<JointTransform> bindPose;  // pozy lokalne
        std::vector<Mat4>        inverseBind;  // model -> przestrzeń kości (liczone w Finalize)

        size_t JointCount() const { return names.size(); }
        int FindJoint(const std::string& n) const
        {
            for (size_t i = 0; i < names.size(); ++i) if (names[i] == n) return static_cast<int>(i);
            return -1;
        }
        int AddJoint(const std::string& name, int parent, const JointTransform& local)
        {
            names.push_back(name); parents.push_back(parent); bindPose.push_back(local);
            return static_cast<int>(names.size()) - 1;
        }
        // Liczy inverseBind z bindPose (jeśli importer nie dostarcza własnych macierzy).
        void Finalize();
        bool Valid() const;
    };

    template <class T> struct Track
    {
        std::vector<float> times;   // rosnąco
        std::vector<T>     values;
        bool Empty() const { return times.empty(); }
    };
    struct JointTrack { Track<Vec3> pos; Track<Quat> rot; Track<Vec3> scl; };

    struct AnimationClip
    {
        std::string name;
        float duration = 1.0f;
        bool  loop = true;
        std::vector<JointTrack> tracks; // indeks = indeks kości; pusty/krótszy => poza bindowa
    };

    // --- Próbkowanie i blending ---
    void SampleClip(const Skeleton& skel, const AnimationClip& clip, float time, Pose& out);
    void BlendPoses(const Pose& a, const Pose& b, float w, Pose& out);           // out = lerp(a,b,w); dopuszczalne out==a
    void ComputeGlobals(const Skeleton& skel, const Pose& pose, std::vector<Mat4>& globals);
    void ComputeSkinMatrices(const Skeleton& skel, const std::vector<Mat4>& globals, std::vector<Mat4>& out);
}
