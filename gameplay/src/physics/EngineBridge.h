#pragma once
// Mostek do DirectXMath / renderera Gemini. Plik NIE był kompilowany (brak DirectXMath w środowisku autora).
// Jedyne miejsce, które zna DirectX; reszta modułu jest od niego niezależna.
#include "CameraTPP.h"
#include "../animation/Animator.h"
#include <DirectXMath.h>
#include <cstring>

namespace eage::bridge
{
    inline DirectX::XMFLOAT3 ToXM(const math::Vec3& v) { return { v.x, v.y, v.z }; }
    inline math::Vec3 FromXM(const DirectX::XMFLOAT3& v) { return { v.x, v.y, v.z }; }

    // Macierz widoku (lewoskrętna, Y w górę) z kamery TPP.
    inline DirectX::XMMATRIX ViewMatrixLH(const physics::CameraView& v)
    {
        using namespace DirectX;
        return XMMatrixLookAtLH(XMVectorSet(v.position.x, v.position.y, v.position.z, 1.0f),
                                XMVectorSet(v.target.x, v.target.y, v.target.z, 1.0f),
                                XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f));
    }

    // Macierz świata skrzydła drzwi: obrót wokół osi Y w punkcie zawiasu (mesh drzwi zamodelowany w stanie zamkniętym).
    inline DirectX::XMMATRIX DoorWorldMatrix(float angleRad, const math::Vec3& hinge)
    {
        using namespace DirectX;
        return XMMatrixTranslation(-hinge.x, -hinge.y, -hinge.z) * XMMatrixRotationY(angleRad) *
               XMMatrixTranslation(hinge.x, hinge.y, hinge.z);
    }

    // Kopia macierzy skinningu do bufora stałego (b3); bez transpozycji (patrz SkinnedVS.hlsl).
    inline size_t CopySkinMatrices(const anim::Animator& a, DirectX::XMFLOAT4X4* dst, size_t maxBones = anim::kMaxBones)
    {
        const size_t n = std::min(a.SkinMatrices().size(), maxBones);
        if (n) std::memcpy(dst, a.SkinMatrices().data(), n * sizeof(DirectX::XMFLOAT4X4));
        return n;
    }
}
