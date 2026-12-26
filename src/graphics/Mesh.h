#pragma once

#include "GraphicsTypes.h"
#include <d3d11.h>
#include <wrl/client.h>
#include <cstdint>
#include <span>
#include <vector>

namespace eage::graphics
{
    struct MeshData
    {
        std::vector<VertexStandard> vertices;
        std::vector<uint32_t>       indices;
    };

    class Mesh
    {
    public:
        Mesh() = default;
        ~Mesh() = default;

        Mesh(const Mesh&) = delete;
        Mesh& operator=(const Mesh&) = delete;
        Mesh(Mesh&&) noexcept = default;
        Mesh& operator=(Mesh&&) noexcept = default;

        bool Create(
            ID3D11Device* device,
            std::span<const VertexStandard> vertices,
            std::span<const uint32_t> indices,
            bool dynamicVertices = false
        );

        bool CreateFromData(ID3D11Device* device, const MeshData& data, bool dynamicVertices = false);

        bool UpdateDynamicVertices(ID3D11DeviceContext* context, std::span<const VertexStandard> vertices);

        void Bind(ID3D11DeviceContext* context) const;
        void Draw(ID3D11DeviceContext* context) const;
        void Reset();

        [[nodiscard]] uint32_t GetVertexCount() const noexcept { return m_vertexCount; }
        [[nodiscard]] uint32_t GetIndexCount() const noexcept { return m_indexCount; }
        [[nodiscard]] bool IsValid() const noexcept { return m_vertexBuffer != nullptr && m_indexBuffer != nullptr; }

        [[nodiscard]] static MeshData CreateBoxData(float width = 1.0f, float height = 1.0f, float depth = 1.0f);

    private:
        Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;
        Microsoft::WRL::ComPtr<ID3D11Buffer> m_indexBuffer;
        uint32_t                             m_vertexCount    = 0;
        uint32_t                             m_vertexCapacity = 0;
        uint32_t                             m_indexCount     = 0;
        bool                                 m_isDynamic      = false;
    };
}
