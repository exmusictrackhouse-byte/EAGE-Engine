#pragma once

#include "GraphicsTypes.h"
#include "Texture2D.h"
#include <d3d11.h>
#include <wrl/client.h>
#include <cstring>
#include <memory>

namespace eage::graphics
{
    class Material
    {
    public:
        Material() = default;
        ~Material() = default;

        Material(const Material&) = delete;
        Material& operator=(const Material&) = delete;

        bool Initialize(ID3D11Device* device)
        {
            if (!device)
            {
                return false;
            }

            D3D11_BUFFER_DESC cbDesc{};
            cbDesc.ByteWidth      = sizeof(MaterialConstants);
            cbDesc.Usage          = D3D11_USAGE_DYNAMIC;
            cbDesc.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
            cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

            if (FAILED(device->CreateBuffer(&cbDesc, nullptr, &m_constantBuffer)))
            {
                return false;
            }

            D3D11_SAMPLER_DESC sampDesc{};
            sampDesc.Filter         = D3D11_FILTER_ANISOTROPIC;
            sampDesc.AddressU       = D3D11_TEXTURE_ADDRESS_WRAP;
            sampDesc.AddressV       = D3D11_TEXTURE_ADDRESS_WRAP;
            sampDesc.AddressW       = D3D11_TEXTURE_ADDRESS_WRAP;
            sampDesc.MaxAnisotropy  = 4;
            sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
            sampDesc.MinLOD         = 0.0f;
            sampDesc.MaxLOD         = D3D11_FLOAT32_MAX;

            if (FAILED(device->CreateSamplerState(&sampDesc, &m_linearSampler)))
            {
                return false;
            }

            m_dirty = true;
            return true;
        }

        void SetBaseColor(const DirectX::XMFLOAT4& color) noexcept
        {
            m_constants.baseColor = color;
            m_dirty = true;
        }

        void SetSurfaceParams(float roughness, float specular, float shadowBias = 0.002f, float alphaCutoff = 0.0f) noexcept
        {
            m_constants.surfaceParams = { roughness, specular, shadowBias, alphaCutoff };
            m_dirty = true;
        }

        void SetAlbedoTexture(std::shared_ptr<Texture2D> texture) noexcept
        {
            m_albedoTexture = std::move(texture);
        }

        void SetNormalTexture(std::shared_ptr<Texture2D> texture) noexcept
        {
            m_normalTexture = std::move(texture);
        }

        void Bind(ID3D11DeviceContext* context, const Texture2D* fallbackWhite, const Texture2D* fallbackFlatNormal)
        {
            if (!context || !m_constantBuffer)
            {
                return;
            }

            if (m_dirty)
            {
                D3D11_MAPPED_SUBRESOURCE mapped{};
                if (SUCCEEDED(context->Map(m_constantBuffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
                {
                    std::memcpy(mapped.pData, &m_constants, sizeof(MaterialConstants));
                    context->Unmap(m_constantBuffer.Get(), 0);
                    m_dirty = false;
                }
            }

            ID3D11Buffer* cb = m_constantBuffer.Get();
            const uint32_t cbSlot = static_cast<uint32_t>(ConstantBufferSlot::Material);
            context->PSSetConstantBuffers(cbSlot, 1, &cb);

            ID3D11ShaderResourceView* srvs[2] = {
                m_albedoTexture && m_albedoTexture->IsValid()
                    ? m_albedoTexture->GetSRV()
                    : (fallbackWhite ? fallbackWhite->GetSRV() : nullptr),
                m_normalTexture && m_normalTexture->IsValid()
                    ? m_normalTexture->GetSRV()
                    : (fallbackFlatNormal ? fallbackFlatNormal->GetSRV() : nullptr)
            };
            context->PSSetShaderResources(static_cast<uint32_t>(ShaderTextureSlot::Albedo), 2, srvs);

            ID3D11SamplerState* sampler = m_linearSampler.Get();
            context->PSSetSamplers(static_cast<uint32_t>(SamplerSlot::LinearWrap), 1, &sampler);
        }

        [[nodiscard]] const MaterialConstants& GetConstants() const noexcept { return m_constants; }

    private:
        MaterialConstants                            m_constants{};
        Microsoft::WRL::ComPtr<ID3D11Buffer>         m_constantBuffer;
        Microsoft::WRL::ComPtr<ID3D11SamplerState>   m_linearSampler;
        std::shared_ptr<Texture2D>                   m_albedoTexture;
        std::shared_ptr<Texture2D>                   m_normalTexture;
        bool                                         m_dirty = true;
    };
}
