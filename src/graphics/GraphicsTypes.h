#pragma once

#include <d3d11.h>
#include <DirectXMath.h>
#include <cstdint>

namespace eage::graphics
{
    enum class ConstantBufferSlot : uint32_t
    {
        Frame    = 0, // b0
        Material = 1, // b1
        Object   = 2  // b2
    };

    enum class ShaderTextureSlot : uint32_t
    {
        Albedo    = 0, // t0
        Normal    = 1, // t1
        ShadowMap = 2  // t2
    };

    enum class SamplerSlot : uint32_t
    {
        LinearWrap       = 0, // s0
        ShadowComparison = 1  // s1
    };

    enum class QualityPreset : uint8_t
    {
        High   = 0,
        Medium = 1,
        Low    = 2
    };

    struct VertexStandard
    {
        DirectX::XMFLOAT3 position{ 0.0f, 0.0f, 0.0f };
        DirectX::XMFLOAT3 normal{ 0.0f, 1.0f, 0.0f };
        DirectX::XMFLOAT2 texCoord{ 0.0f, 0.0f };
    };

    struct alignas(16) FrameConstants
    {
        DirectX::XMFLOAT4X4 viewProj{};
        DirectX::XMFLOAT4   cameraPos{ 0.0f, 0.0f, 0.0f, 0.0f };       // xyz = pozycja kamery, w = czas (s)
        DirectX::XMFLOAT4   sunDirIntensity{ 0.0f, -1.0f, 0.0f, 1.0f };// xyz = znormalizowany kierunek światła, w = natężenie
        DirectX::XMFLOAT4   sunColor{ 1.0f, 0.98f, 0.95f, 0.15f };     // rgb = kolor słońca, a = natężenie ambient
        DirectX::XMFLOAT4   fogColorStart{ 0.55f, 0.65f, 0.75f, 25.0f };// rgb = kolor mgły, a = dystans startu
        DirectX::XMFLOAT4   fogParams{ 120.0f, 1.0f, 0.0f, 0.0f };     // x = dystans końca lub gęstość, y = tryb (0=brak, 1=liniowa, 2=exp), zw = rezerwa
        DirectX::XMFLOAT4 flashDirection{0,0,1,22}; // xyz kierunek latarki, w zasieg
    };
    static_assert(sizeof(FrameConstants) % 16 == 0, "FrameConstants musi być wyrównany do 16 bajtów.");

    struct alignas(16) MaterialConstants
    {
        DirectX::XMFLOAT4 baseColor{ 1.0f, 1.0f, 1.0f, 1.0f };  // rgba
        DirectX::XMFLOAT4 surfaceParams{ 0.5f, 0.04f, 0.002f, 0.0f }; // x = roughness, y = specular/metallic, z = shadowBias, w = alphaCutoff
        DirectX::XMFLOAT4 detailParams{0,0,1,0};
    };
    static_assert(sizeof(MaterialConstants) % 16 == 0, "MaterialConstants musi być wyrównany do 16 bajtów.");

    struct alignas(16) ObjectConstants
    {
        DirectX::XMFLOAT4X4 world{};
        DirectX::XMFLOAT4X4 normalWorld{}; // inverse transpose of world, supplied by renderer
        DirectX::XMFLOAT4   tintColor{ 1.0f, 1.0f, 1.0f, 1.0f }; // np. podświetlenie zaznaczonego obiektu
    };
    static_assert(sizeof(ObjectConstants) % 16 == 0, "ObjectConstants musi być wyrównany do 16 bajtów.");

    struct FramePerformanceStats
    {
        double        gpuFrameMs        = 0.0;
        double        cpuFrameMs        = 0.0;
        uint32_t      drawCalls         = 0;
        uint32_t      triangles         = 0;
        uint32_t      stateChanges      = 0;
        bool          gpuTimingValid    = false;
        QualityPreset recommendedPreset = QualityPreset::High;
    };
}
