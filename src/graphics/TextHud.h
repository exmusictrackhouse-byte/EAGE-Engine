#pragma once
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace eage::graphics {
// Small dependency-free ASCII debug UI. Coordinates are in a 1280x720 canvas.
class TextHud {
    struct Vertex { float x,y,r,g,b; };
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vs;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> ps;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> layout;
    Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
    std::vector<Vertex> vertices;
    static constexpr unsigned Capacity=300000;
    static void Check(HRESULT hr) { if(FAILED(hr)) throw std::runtime_error("MFC HUD initialization failed"); }
    static const char* Glyph(char ch) {
        switch(static_cast<char>(std::toupper(static_cast<unsigned char>(ch)))) {
        case 'A':return "01110100011000111111100011000110001";
        case 'B':return "11110100011000111110100011000111110";
        case 'C':return "01111100001000010000100001000001111";
        case 'D':return "11110100011000110001100011000111110";
        case 'E':return "11111100001000011110100001000011111";
        case 'F':return "11111100001000011110100001000010000";
        case 'G':return "01111100001000010111100011000101111";
        case 'H':return "10001100011000111111100011000110001";
        case 'I':return "11111001000010000100001000010011111";
        case 'J':return "00111000100001000010000101001001100";
        case 'K':return "10001100101010011000101001001010001";
        case 'L':return "10000100001000010000100001000011111";
        case 'M':return "10001110111010110101100011000110001";
        case 'N':return "10001110011010110011100011000110001";
        case 'O':return "01110100011000110001100011000101110";
        case 'P':return "11110100011000111110100001000010000";
        case 'Q':return "01110100011000110001101011001001101";
        case 'R':return "11110100011000111110101001001010001";
        case 'S':return "01111100001000001110000010000111110";
        case 'T':return "11111001000010000100001000010000100";
        case 'U':return "10001100011000110001100011000101110";
        case 'V':return "10001100011000110001100010101000100";
        case 'W':return "10001100011000110101101011010101010";
        case 'X':return "10001100010101000100010101000110001";
        case 'Y':return "10001100010101000100001000010000100";
        case 'Z':return "11111000010001000100010001000011111";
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
        case '-':return "00000000000000011111000000000000000";
        case '+':return "00000001000010011111001000010000000";
        case '.':return "00000000000000000000000000011000110";
        case ':':return "00000001100011000000001100011000000";
        case '/':return "00001000010001000100010001000010000";
        case '[':return "01110010000100001000010000100001110";
        case ']':return "01110000100001000010000100001001110";
        case '>':return "10000010000001000001000100100010000";
        case '(':return "00010001000100001000010000010000010";
        case ')':return "01000001000001000010000100010001000";
        case '=':return "00000000001111100000111110000000000";
        default:return "00000000000000000000000000000000000";
        }
    }
public:
    void Init(ID3D11Device* device) {
        constexpr char shader[]=R"(
struct V {float2 p:POSITION;float3 c:COLOR0;};
struct O {float4 p:SV_POSITION;float3 c:COLOR0;};
O VS(V v){O o;o.p=float4(v.p,0,1);o.c=v.c;return o;}
float4 PS(O i):SV_TARGET{return float4(i.c,1);})";
        Microsoft::WRL::ComPtr<ID3DBlob> v,p;
        Check(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"VS","vs_5_0",0,0,&v,nullptr));
        Check(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"PS","ps_5_0",0,0,&p,nullptr));
        Check(device->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs));
        Check(device->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps));
        D3D11_INPUT_ELEMENT_DESC elements[]={
            {"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,8,D3D11_INPUT_PER_VERTEX_DATA,0}};
        Check(device->CreateInputLayout(elements,2,v->GetBufferPointer(),v->GetBufferSize(),&layout));
        D3D11_BUFFER_DESC b{}; b.ByteWidth=Capacity*sizeof(Vertex); b.Usage=D3D11_USAGE_DYNAMIC;
        b.BindFlags=D3D11_BIND_VERTEX_BUFFER; b.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        Check(device->CreateBuffer(&b,nullptr,&buffer)); vertices.reserve(Capacity);
    }
    void Begin() { vertices.clear(); }
    void Rect(float x,float y,float width,float height,float r,float g,float b) {
        if(vertices.size()+6>Capacity)return;
        const float l=x/640-1,t=1-y/360,rr=(x+width)/640-1,bb=1-(y+height)/360;
        vertices.insert(vertices.end(),{{l,t,r,g,b},{rr,t,r,g,b},{l,bb,r,g,b},
                                       {l,bb,r,g,b},{rr,t,r,g,b},{rr,bb,r,g,b}});
    }
    void Text(float x,float y,float scale,std::string_view text,float r=.87f,float g=.91f,float b=.94f) {
        for(char ch:text){ const char* glyph=Glyph(ch);
            for(int row=0;row<7;++row)for(int col=0;col<5;++col)
                if(glyph[row*5+col]=='1')Rect(x+col*scale,y+row*scale,scale,scale,r,g,b);
            x+=6*scale;
        }
    }
    void Draw(ID3D11DeviceContext* context) {
        if(vertices.empty())return;
        D3D11_MAPPED_SUBRESOURCE mapped{};
        Check(context->Map(buffer.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&mapped));
        std::memcpy(mapped.pData,vertices.data(),vertices.size()*sizeof(Vertex)); context->Unmap(buffer.Get(),0);
        UINT stride=sizeof(Vertex),offset=0; ID3D11Buffer* vb=buffer.Get();
        context->IASetVertexBuffers(0,1,&vb,&stride,&offset); context->IASetInputLayout(layout.Get());
        context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(vs.Get(),nullptr,0);context->PSSetShader(ps.Get(),nullptr,0);
        context->Draw(static_cast<UINT>(vertices.size()),0);
    }
};
}
