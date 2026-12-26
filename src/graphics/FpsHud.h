#pragma once
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <string>
#include <vector>
#include <cstring>
#include <stdexcept>

namespace eage::graphics {
class FpsHud {
    struct V { float x,y,r,g,b; };
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vs;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> ps;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> layout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
    std::vector<V> vertices;
    static constexpr unsigned capacity=12000;
    static void Check(HRESULT hr) { if(FAILED(hr)) throw std::runtime_error("FPS HUD initialization failed"); }
    static const char* Glyph(char ch) {
        switch(ch) {
        case '0':return "01110100011001110101110011000101110";
        case '1':return "00100011000010000100001000010001110";
        case '2':return "01110100010000100010001000100011111";
        case '3':return "11110000010000101110000010000111110";
        case '4':return "00010001100101010010111110001000010";
        case '5':return "11111100001000011110000010000111110";
        case '6':return "01110100001000011110100011000101110";
        case '7':return "11111000010001000100010000100001000";
        case '8':return "01110100011000101110100011000101110";
        case '9':return "01110100011000101111000010000101110";
        case 'F':return "11111100001000011110100001000010000";
        case 'P':return "11110100011000111110100001000010000";
        case 'S':return "01111100001000001110000010000111110";
        case 'V':return "10001100011000110001100010101000100";
        case 'Y':return "10001100010101000100001000010000100";
        case 'N':return "10001110011010110011100011000110001";
        case 'C':return "01111100001000010000100001000001111";
        case 'O':return "01110100011000110001100011000101110";
        case '-':return "00000000000000011111000000000000000";
        default: return "00000000000000000000000000000000000";
        }
    }
    void Rect(float x,float y,float w,float h,float r,float g,float b) {
        const float l=x/640.f-1.f, t=1.f-y/360.f, rr=(x+w)/640.f-1.f, bb=1.f-(y+h)/360.f;
        vertices.insert(vertices.end(), {{l,t,r,g,b},{rr,t,r,g,b},{l,bb,r,g,b},{l,bb,r,g,b},{rr,t,r,g,b},{rr,bb,r,g,b}});
    }
public:
    void Init(ID3D11Device* d) {
        static constexpr char shader[]=R"(
struct V {float2 p:POSITION;float3 c:COLOR0;};
struct O {float4 p:SV_POSITION;float3 c:COLOR0;};
O VS(V v){O o;o.p=float4(v.p,0,1);o.c=v.c;return o;}
float4 PS(O i):SV_TARGET{return float4(i.c,1);}
)";
        Microsoft::WRL::ComPtr<ID3DBlob> v,p;
        Check(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"VS","vs_5_0",0,0,&v,nullptr));
        Check(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"PS","ps_5_0",0,0,&p,nullptr));
        Check(d->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs));
        Check(d->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps));
        D3D11_INPUT_ELEMENT_DESC elements[]={{"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},{"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,8,D3D11_INPUT_PER_VERTEX_DATA,0}};
        Check(d->CreateInputLayout(elements,2,v->GetBufferPointer(),v->GetBufferSize(),&layout));
        D3D11_BUFFER_DESC b{};b.ByteWidth=capacity*sizeof(V);b.Usage=D3D11_USAGE_DYNAMIC;b.BindFlags=D3D11_BIND_VERTEX_BUFFER;b.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        Check(d->CreateBuffer(&b,nullptr,&buffer));vertices.reserve(capacity);
    }
    void Draw(ID3D11DeviceContext* c,int fps,bool sync) {
        const std::string text="FPS "+(fps>=0?std::to_string(fps):std::string("--"))+"  VSYNC "+(sync?"ON":"OFF");
        vertices.clear();Rect(8,8,14.f+18.f*float(text.size()),33,.025f,.03f,.035f);
        float x=15;
        for(char ch:text){const char* glyph=Glyph(ch);for(int y=0;y<7;++y)for(int j=0;j<5;++j)if(glyph[y*5+j]=='1')Rect(x+j*3.f,14+y*3.f,3,3,.84f,.96f,.86f);x+=18;}
        if(vertices.size()>capacity)return;
        D3D11_MAPPED_SUBRESOURCE mapped{};if(FAILED(c->Map(buffer.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped)))return;
        std::memcpy(mapped.pData,vertices.data(),vertices.size()*sizeof(V));c->Unmap(buffer.Get(),0);
        UINT stride=sizeof(V),offset=0;ID3D11Buffer* b=buffer.Get();c->IASetVertexBuffers(0,1,&b,&stride,&offset);c->IASetInputLayout(layout.Get());c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(ps.Get(),nullptr,0);c->Draw(static_cast<UINT>(vertices.size()),0);
    }
};
}
