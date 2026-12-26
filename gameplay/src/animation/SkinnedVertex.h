#pragma once
// Format wierzchołka dla meshy ze skinningiem (rozszerzenie VertexStandard od Gemini; nie modyfikuje jego plików).
// Layout wejściowy D3D11:
//   POSITION R32G32B32_FLOAT @0, NORMAL R32G32B32_FLOAT @12, TEXCOORD0 R32G32_FLOAT @24,
//   BLENDINDICES R8G8B8A8_UINT @32, BLENDWEIGHT R8G8B8A8_UNORM @36. Stride = 40 B.
#include <cstdint>
namespace eage::anim
{
    struct VertexSkinned
    {
        float   position[3];
        float   normal[3];
        float   texCoord[2];
        uint8_t boneIndex[4];
        uint8_t boneWeight[4]; // UNORM; suma ~255
    };
    static_assert(sizeof(VertexSkinned) == 40, "VertexSkinned musi mieć 40 B (zgodne z layoutem wejściowym).");
}
