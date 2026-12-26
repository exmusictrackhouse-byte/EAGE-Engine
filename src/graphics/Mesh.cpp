#include "Mesh.h"
#include <cstring>
#include <algorithm>
#include <limits>

namespace eage::graphics
{
    bool Mesh::Create(
        ID3D11Device* device,
        std::span<const VertexStandard> vertices,
        std::span<const uint32_t> indices,
        bool dynamicVertices)
    {
        if (!device || vertices.empty() || indices.empty() || indices.size() % 3 != 0 ||
            vertices.size() > (std::numeric_limits<UINT>::max)() / sizeof(VertexStandard) ||
            indices.size() > (std::numeric_limits<UINT>::max)() / sizeof(uint32_t) ||
            std::any_of(indices.begin(), indices.end(), [&](uint32_t i){ return i >= vertices.size(); }))
        {
            return false;
        }

        Reset();

        D3D11_BUFFER_DESC vbDesc{};
        vbDesc.ByteWidth      = static_cast<UINT>(vertices.size() * sizeof(VertexStandard));
        vbDesc.Usage          = dynamicVertices ? D3D11_USAGE_DYNAMIC : D3D11_USAGE_IMMUTABLE;
        vbDesc.BindFlags      = D3D11_BIND_VERTEX_BUFFER;
        vbDesc.CPUAccessFlags = dynamicVertices ? D3D11_CPU_ACCESS_WRITE : 0;

        D3D11_SUBRESOURCE_DATA vbData{};
        vbData.pSysMem = vertices.data();

        if (FAILED(device->CreateBuffer(&vbDesc, &vbData, &m_vertexBuffer)))
        {
            Reset();
            return false;
        }

        D3D11_BUFFER_DESC ibDesc{};
        ibDesc.ByteWidth = static_cast<UINT>(indices.size() * sizeof(uint32_t));
        ibDesc.Usage     = D3D11_USAGE_IMMUTABLE;
        ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

        D3D11_SUBRESOURCE_DATA ibData{};
        ibData.pSysMem = indices.data();

        if (FAILED(device->CreateBuffer(&ibDesc, &ibData, &m_indexBuffer)))
        {
            Reset();
            return false;
        }

        m_vertexCount    = static_cast<uint32_t>(vertices.size());
        m_vertexCapacity = m_vertexCount;
        m_indexCount     = static_cast<uint32_t>(indices.size());
        m_isDynamic      = dynamicVertices;
        return true;
    }

    bool Mesh::CreateFromData(ID3D11Device* device, const MeshData& data, bool dynamicVertices)
    {
        return Create(device, data.vertices, data.indices, dynamicVertices);
    }

    bool Mesh::UpdateDynamicVertices(ID3D11DeviceContext* context, std::span<const VertexStandard> vertices)
    {
        if (!context || !m_isDynamic || !m_vertexBuffer || vertices.empty() || vertices.size() != m_vertexCapacity)
        {
            return false;
        }

        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (FAILED(context->Map(m_vertexBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
        {
            return false;
        }

        std::memcpy(mapped.pData, vertices.data(), vertices.size() * sizeof(VertexStandard));
        context->Unmap(m_vertexBuffer.Get(), 0);
        m_vertexCount = static_cast<uint32_t>(vertices.size());
        return true;
    }

    void Mesh::Bind(ID3D11DeviceContext* context) const
    {
        if (!context || !IsValid())
        {
            return;
        }

        const UINT stride = sizeof(VertexStandard);
        const UINT offset = 0;
        ID3D11Buffer* vb = m_vertexBuffer.Get();

        context->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
        context->IASetIndexBuffer(m_indexBuffer.Get(), DXGI_FORMAT_R32_UINT, 0);
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    }

    void Mesh::Draw(ID3D11DeviceContext* context) const
    {
        if (!context || !IsValid())
        {
            return;
        }
        context->DrawIndexed(m_indexCount, 0, 0);
    }

    void Mesh::Reset()
    {
        m_vertexBuffer.Reset();
        m_indexBuffer.Reset();
        m_vertexCount    = 0;
        m_vertexCapacity = 0;
        m_indexCount     = 0;
        m_isDynamic      = false;
    }

    MeshData Mesh::CreateBoxData(float width, float height, float depth)
    {
        const float hx = width * 0.5f;
        const float hy = height * 0.5f;
        const float hz = depth * 0.5f;

        MeshData data{};
        data.vertices = {
            { { -hx, -hy,  hz }, {  0.0f,  0.0f,  1.0f }, { 0.0f, 1.0f } },
            { {  hx, -hy,  hz }, {  0.0f,  0.0f,  1.0f }, { 1.0f, 1.0f } },
            { {  hx,  hy,  hz }, {  0.0f,  0.0f,  1.0f }, { 1.0f, 0.0f } },
            { { -hx,  hy,  hz }, {  0.0f,  0.0f,  1.0f }, { 0.0f, 0.0f } },

            { {  hx, -hy, -hz }, {  0.0f,  0.0f, -1.0f }, { 0.0f, 1.0f } },
            { { -hx, -hy, -hz }, {  0.0f,  0.0f, -1.0f }, { 1.0f, 1.0f } },
            { { -hx,  hy, -hz }, {  0.0f,  0.0f, -1.0f }, { 1.0f, 0.0f } },
            { {  hx,  hy, -hz }, {  0.0f,  0.0f, -1.0f }, { 0.0f, 0.0f } },

            { { -hx, -hy, -hz }, { -1.0f,  0.0f,  0.0f }, { 0.0f, 1.0f } },
            { { -hx, -hy,  hz }, { -1.0f,  0.0f,  0.0f }, { 1.0f, 1.0f } },
            { { -hx,  hy,  hz }, { -1.0f,  0.0f,  0.0f }, { 1.0f, 0.0f } },
            { { -hx,  hy, -hz }, { -1.0f,  0.0f,  0.0f }, { 0.0f, 0.0f } },

            { {  hx, -hy,  hz }, {  1.0f,  0.0f,  0.0f }, { 0.0f, 1.0f } },
            { {  hx, -hy, -hz }, {  1.0f,  0.0f,  0.0f }, { 1.0f, 1.0f } },
            { {  hx,  hy, -hz }, {  1.0f,  0.0f,  0.0f }, { 1.0f, 0.0f } },
            { {  hx,  hy,  hz }, {  1.0f,  0.0f,  0.0f }, { 0.0f, 0.0f } },

            { { -hx,  hy,  hz }, {  0.0f,  1.0f,  0.0f }, { 0.0f, 1.0f } },
            { {  hx,  hy,  hz }, {  0.0f,  1.0f,  0.0f }, { 1.0f, 1.0f } },
            { {  hx,  hy, -hz }, {  0.0f,  1.0f,  0.0f }, { 1.0f, 0.0f } },
            { { -hx,  hy, -hz }, {  0.0f,  1.0f,  0.0f }, { 0.0f, 0.0f } },

            { { -hx, -hy, -hz }, {  0.0f, -1.0f,  0.0f }, { 0.0f, 1.0f } },
            { {  hx, -hy, -hz }, {  0.0f, -1.0f,  0.0f }, { 1.0f, 1.0f } },
            { {  hx, -hy,  hz }, {  0.0f, -1.0f,  0.0f }, { 1.0f, 0.0f } },
            { { -hx, -hy,  hz }, {  0.0f, -1.0f,  0.0f }, { 0.0f, 0.0f } }
        };

        data.indices = {
             0,  1,  2,   0,  2,  3,
             4,  5,  6,   4,  6,  7,
             8,  9, 10,   8, 10, 11,
            12, 13, 14,  12, 14, 15,
            16, 17, 18,  16, 18, 19,
            20, 21, 22,  20, 22, 23
        };

        return data;
    }
}
