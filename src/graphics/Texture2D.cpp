#include "Texture2D.h"
#include <array>
#include <vector>
#include <algorithm>

namespace eage::graphics
{
    bool Texture2D::CreateFromRGBA8(
        ID3D11Device* device,
        uint32_t width,
        uint32_t height,
        std::span<const uint8_t> rgbaPixels,
        bool srgb)
    {
        if (!device || width == 0 || height == 0 || width > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION || height > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION)
        {
            return false;
        }

        const size_t expectedBytes = static_cast<size_t>(width) * static_cast<size_t>(height) * 4u;
        if (rgbaPixels.size() < expectedBytes)
        {
            return false;
        }

        Reset();

        const DXGI_FORMAT format = srgb ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;

        D3D11_TEXTURE2D_DESC texDesc{};
        texDesc.Width              = width;
        texDesc.Height             = height;
        std::vector<std::vector<uint8_t>> mip;
        std::vector<D3D11_SUBRESOURCE_DATA> init;
        mip.emplace_back(rgbaPixels.begin(), rgbaPixels.begin()+expectedBytes);
        uint32_t mw=width,mh=height;
        while(mw>1||mh>1){
            uint32_t nw=std::max(1u,mw/2),nh=std::max(1u,mh/2);std::vector<uint8_t> next(size_t(nw)*nh*4);
            const auto& prev=mip.back();
            for(uint32_t y=0;y<nh;++y)for(uint32_t x=0;x<nw;++x)for(uint32_t k=0;k<4;++k){
                unsigned sum=0,count=0; for(uint32_t dy=y*mh/nh;dy<(y+1)*mh/nh;++dy)for(uint32_t dx=x*mw/nw;dx<(x+1)*mw/nw;++dx){sum+=prev[(size_t(dy)*mw+dx)*4+k];++count;}
                next[(size_t(y)*nw+x)*4+k]=uint8_t((sum+count/2)/count);
            }
            mip.push_back(std::move(next));mw=nw;mh=nh;
        }
        mw=width;mh=height;for(const auto& pixels:mip){D3D11_SUBRESOURCE_DATA sub{};sub.pSysMem=pixels.data();sub.SysMemPitch=mw*4;init.push_back(sub);mw=std::max(1u,mw/2);mh=std::max(1u,mh/2);}
        texDesc.MipLevels          = static_cast<UINT>(mip.size());
        texDesc.ArraySize          = 1;
        texDesc.Format             = format;
        texDesc.SampleDesc.Count   = 1;
        texDesc.SampleDesc.Quality = 0;
        texDesc.Usage              = D3D11_USAGE_IMMUTABLE;
        texDesc.BindFlags          = D3D11_BIND_SHADER_RESOURCE;

        if (FAILED(device->CreateTexture2D(&texDesc, init.data(), &m_texture)))
        {
            Reset();
            return false;
        }

        D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
        srvDesc.Format                    = format;
        srvDesc.ViewDimension             = D3D11_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MostDetailedMip = 0;
        srvDesc.Texture2D.MipLevels       = texDesc.MipLevels;

        if (FAILED(device->CreateShaderResourceView(m_texture.Get(), &srvDesc, &m_srv)))
        {
            Reset();
            return false;
        }

        m_width  = width;
        m_height = height;
        return true;
    }

    bool Texture2D::CreateSolidColor(
        ID3D11Device* device,
        uint8_t r,
        uint8_t g,
        uint8_t b,
        uint8_t a,
        bool srgb)
    {
        const std::array<uint8_t, 4> pixel{ r, g, b, a };
        return CreateFromRGBA8(device, 1, 1, pixel, srgb);
    }

    void Texture2D::BindPS(ID3D11DeviceContext* context, uint32_t slot) const
    {
        if (!context)
        {
            return;
        }
        ID3D11ShaderResourceView* srv = m_srv.Get();
        context->PSSetShaderResources(slot, 1, &srv);
    }

    void Texture2D::Reset()
    {
        m_srv.Reset();
        m_texture.Reset();
        m_width  = 0;
        m_height = 0;
    }
}
