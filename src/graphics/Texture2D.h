#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <cstdint>
#include <span>

namespace eage::graphics
{
    class Texture2D
    {
    public:
        Texture2D() = default;
        ~Texture2D() = default;

        Texture2D(const Texture2D&) = delete;
        Texture2D& operator=(const Texture2D&) = delete;
        Texture2D(Texture2D&&) noexcept = default;
        Texture2D& operator=(Texture2D&&) noexcept = default;

        bool CreateFromRGBA8(
            ID3D11Device* device,
            uint32_t width,
            uint32_t height,
            std::span<const uint8_t> rgbaPixels,
            bool srgb = true
        );

        bool CreateSolidColor(
            ID3D11Device* device,
            uint8_t r,
            uint8_t g,
            uint8_t b,
            uint8_t a = 255,
            bool srgb = true
        );

        void BindPS(ID3D11DeviceContext* context, uint32_t slot) const;
        void Reset();

        [[nodiscard]] ID3D11Texture2D* GetTexture() const noexcept { return m_texture.Get(); }
        [[nodiscard]] ID3D11ShaderResourceView* GetSRV() const noexcept { return m_srv.Get(); }
        [[nodiscard]] uint32_t GetWidth() const noexcept { return m_width; }
        [[nodiscard]] uint32_t GetHeight() const noexcept { return m_height; }
        [[nodiscard]] bool IsValid() const noexcept { return m_srv != nullptr; }

    private:
        Microsoft::WRL::ComPtr<ID3D11Texture2D>          m_texture;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_srv;
        uint32_t                                         m_width  = 0;
        uint32_t                                         m_height = 0;
    };
}
