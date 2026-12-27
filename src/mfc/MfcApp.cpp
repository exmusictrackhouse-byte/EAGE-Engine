#include "mfc/Valley.h"
#include "MfcApp.h"
#include "mfc/EngineAssembly.h"
#include "mfc/GarageScene.h"
#include "physics/SimpleWorld.h"
#include "physics/CharacterController.h"
#include "graphics/Mesh.h"
#include "graphics/TextHud.h"
#include <d3dcompiler.h>
#include <wincodec.h>
#include <DirectXMath.h>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

namespace eage::mfc {
namespace {
using namespace DirectX;
using namespace eage::graphics;
using Microsoft::WRL::ComPtr;
using math::Vec3;
constexpr UINT Width=1280, Height=720;
constexpr float Reach=2.8f;

void Check(HRESULT result) {
    if(FAILED(result))throw std::runtime_error("MFC Direct3D/WIC error: "+std::to_string(static_cast<unsigned>(result)));
}
LRESULT CALLBACK WindowProc(HWND window,UINT message,WPARAM wp,LPARAM lp) {
    if(message==WM_DESTROY){PostQuitMessage(0);return 0;}
    return DefWindowProcW(window,message,wp,lp);
}
template<class T> ComPtr<ID3D11Buffer> ConstantBuffer(ID3D11Device* device) {
    D3D11_BUFFER_DESC desc{};desc.ByteWidth=sizeof(T);desc.Usage=D3D11_USAGE_DEFAULT;
    desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;ComPtr<ID3D11Buffer> result;
    Check(device->CreateBuffer(&desc,nullptr,&result));return result;
}
ComPtr<ID3DBlob> Shader(const wchar_t* path,const char* profile) {
    ComPtr<ID3DBlob> code,error;
    const auto hr=D3DCompileFromFile(path,nullptr,nullptr,"main",profile,D3DCOMPILE_ENABLE_STRICTNESS,0,&code,&error);
    if(FAILED(hr)&&error)throw std::runtime_error(std::string(static_cast<const char*>(error->GetBufferPointer()),error->GetBufferSize()));
    Check(hr);return code;
}
MeshData CylinderData() {
    MeshData data;constexpr unsigned segments=20;
    for(unsigned i=0;i<segments;++i) {
        const float a=XM_2PI*float(i)/segments,b=XM_2PI*float(i+1)/segments;
        const float ax=std::cos(a),az=std::sin(a),bx=std::cos(b),bz=std::sin(b);
        auto base=static_cast<uint32_t>(data.vertices.size());
        data.vertices.insert(data.vertices.end(),{
            {{ax,-1,az},{ax,0,az},{0,1}},{{bx,-1,bz},{bx,0,bz},{1,1}},
            {{bx,1,bz},{bx,0,bz},{1,0}},{{ax,1,az},{ax,0,az},{0,0}},
            {{0,1,0},{0,1,0},{.5f,.5f}},{{ax,1,az},{0,1,0},{0,0}},{{bx,1,bz},{0,1,0},{1,0}},
            {{0,-1,0},{0,-1,0},{.5f,.5f}},{{bx,-1,bz},{0,-1,0},{1,1}},{{ax,-1,az},{0,-1,0},{0,1}}});
        for(unsigned n:{0u,1u,2u,0u,2u,3u,4u,5u,6u,7u,8u,9u})data.indices.push_back(base+n);
    }
    return data;
}
struct PartVisual { Vec3 offset,half,color; bool cylinder=false; float turnX=0; };
const std::array<PartVisual,PartCount> PartVisuals{{
    {{0,0,0},{.27f,.24f,.68f},{.16f,.29f,.33f}},
    {{0,-.16f,0},{.07f,.61f,.07f},{.49f,.51f,.53f},true,XM_PIDIV2},
    {{0,.10f,-.5f},{.082f,.11f,.082f},{.69f,.70f,.69f},true},
    {{0,.10f,-.3f},{.082f,.11f,.082f},{.69f,.70f,.69f},true},
    {{0,.10f,-.1f},{.082f,.11f,.082f},{.69f,.70f,.69f},true},
    {{0,.10f,.1f},{.082f,.11f,.082f},{.69f,.70f,.69f},true},
    {{0,.10f,.3f},{.082f,.11f,.082f},{.69f,.70f,.69f},true},
    {{0,.10f,.5f},{.082f,.11f,.082f},{.69f,.70f,.69f},true},
    {{.23f,-.22f,-.47f},{.12f,.09f,.12f},{.35f,.37f,.36f}},
    {{0,-.32f,0},{.29f,.08f,.69f},{.21f,.22f,.22f}},
    {{0,.25f,0},{.29f,.01f,.69f},{.55f,.39f,.20f}},
    {{0,.36f,0},{.31f,.10f,.69f},{.55f,.57f,.56f}},
    {{.10f,.48f,0},{.045f,.57f,.045f},{.45f,.46f,.48f},true,XM_PIDIV2},
    {{0,.13f,-.75f},{.28f,.33f,.045f},{.32f,.33f,.34f}},
    {{0,.54f,0},{.29f,.08f,.66f},{.22f,.33f,.37f}},
    {{-.44f,.04f,-.22f},{.13f,.13f,.30f},{.38f,.40f,.38f}},
    {{-.44f,.34f,.13f},{.12f,.07f,.48f},{.45f,.47f,.46f}},
    {{.44f,.34f,.13f},{.12f,.07f,.48f},{.34f,.22f,.15f}},
    {{.40f,-.13f,.50f},{.10f,.17f,.10f},{.18f,.20f,.22f},true,XM_PIDIV2},
    {{.40f,0,-.53f},{.14f,.13f,.14f},{.50f,.51f,.50f},true,XM_PIDIV2},
    {{.13f,.03f,-.83f},{.28f,.24f,.016f},{.045f,.05f,.05f}},
    {{.36f,-.17f,-.20f},{.10f,.13f,.10f},{.74f,.60f,.18f},true},
    {{-.34f,.16f,.27f},{.025f,.025f,.44f},{.50f,.10f,.08f}},
    {{.75f,-.12f,.35f},{.19f,.17f,.25f},{.10f,.12f,.13f}}
}};
constexpr Vec3 EngineOrigin(){return {0,1.35f,5};}

struct Renderer {
    ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> context;ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11Texture2D> back,depth;ComPtr<ID3D11RenderTargetView> target;ComPtr<ID3D11DepthStencilView> depthView;
    ComPtr<ID3D11VertexShader> vs;ComPtr<ID3D11PixelShader> ps;ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11RasterizerState> raster;ComPtr<ID3D11Buffer> frame,object,material;
    ComPtr<ID3D11VertexShader> skyVS;ComPtr<ID3D11PixelShader> skyPS;
    Mesh cube,cylinder,cone;TextHud hud;
    void Init(HWND window,bool warp) {
        DXGI_SWAP_CHAIN_DESC desc{};desc.BufferDesc.Width=Width;desc.BufferDesc.Height=Height;
        desc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;desc.SampleDesc.Count=1;
        desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;desc.BufferCount=1;desc.OutputWindow=window;desc.Windowed=TRUE;
        D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        Check(D3D11CreateDeviceAndSwapChain(nullptr,warp?D3D_DRIVER_TYPE_WARP:D3D_DRIVER_TYPE_HARDWARE,
              nullptr,0,&level,1,D3D11_SDK_VERSION,&desc,&swap,&device,nullptr,&context));
        Check(swap->GetBuffer(0,IID_PPV_ARGS(back.GetAddressOf())));Check(device->CreateRenderTargetView(back.Get(),nullptr,&target));
        D3D11_TEXTURE2D_DESC dd{};dd.Width=Width;dd.Height=Height;dd.MipLevels=dd.ArraySize=1;
        dd.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;dd.SampleDesc.Count=1;dd.BindFlags=D3D11_BIND_DEPTH_STENCIL;
        Check(device->CreateTexture2D(&dd,nullptr,&depth));Check(device->CreateDepthStencilView(depth.Get(),nullptr,&depthView));
        const auto v=Shader(L"shaders/BasicVS.hlsl","vs_5_0"),p=Shader(L"shaders/GaragePS.hlsl","ps_5_0");
        Check(device->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs));
        Check(device->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps));
        const D3D11_INPUT_ELEMENT_DESC elements[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0}};
        Check(device->CreateInputLayout(elements,3,v->GetBufferPointer(),v->GetBufferSize(),&layout));
        D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
        Check(device->CreateRasterizerState(&rd,&raster));
        frame=ConstantBuffer<FrameConstants>(device.Get());object=ConstantBuffer<ObjectConstants>(device.Get());
        material=ConstantBuffer<MaterialConstants>(device.Get());
        if(!cube.CreateFromData(device.Get(),Mesh::CreateBoxData(2,2,2))||
           !cylinder.CreateFromData(device.Get(),CylinderData()))throw std::runtime_error("MFC primitive upload failed");
        auto pine=CylinderData();
        for(auto& vert:pine.vertices)if(vert.position.y>0)vert.position.x=vert.position.z=0;
        if(!cone.CreateFromData(device.Get(),pine))throw std::runtime_error("Tree mesh");
        auto sv=Shader(L"shaders/FullscreenVS.hlsl","vs_5_0"),sp=Shader(L"shaders/AlpsPS.hlsl","ps_5_0");
        Check(device->CreateVertexShader(sv->GetBufferPointer(),sv->GetBufferSize(),nullptr,&skyVS));
        Check(device->CreatePixelShader(sp->GetBufferPointer(),sp->GetBufferSize(),nullptr,&skyPS));
        hud.Init(device.Get());
    }
    void Begin(Vec3 eye,Vec3 direction,bool flashlight) {
        const float sky[]={.37f,.48f,.57f,1};context->ClearRenderTargetView(target.Get(),sky);
        context->ClearDepthStencilView(depthView.Get(),D3D11_CLEAR_DEPTH,1,0);
        ID3D11RenderTargetView* rt=target.Get();context->OMSetRenderTargets(1,&rt,depthView.Get());
        D3D11_VIEWPORT vp{0,0,float(Width),float(Height),0,1};context->RSSetViewports(1,&vp);context->RSSetState(raster.Get());
        context->IASetInputLayout(layout.Get());context->VSSetShader(vs.Get(),nullptr,0);context->PSSetShader(ps.Get(),nullptr,0);
        FrameConstants fc;
        XMStoreFloat4x4(&fc.viewProj,XMMatrixLookToLH(XMVectorSet(eye.x,eye.y,eye.z,1),
            XMVectorSet(direction.x,direction.y,direction.z,0),XMVectorSet(0,1,0,0))*
            XMMatrixPerspectiveFovLH(XM_PIDIV4,float(Width)/Height,.07f,900));
        fc.cameraPos={eye.x,eye.y,eye.z,flashlight?1.f:0.f};fc.sunDirIntensity={.35f,-.9f,.3f,.62f};
        fc.sunColor={.82f,.9f,1,.28f};fc.fogColorStart={.3f,.4f,.48f,35};fc.fogParams={105,1,1,0};
        fc.flashDirection={direction.x,direction.y,direction.z,15};context->UpdateSubresource(frame.Get(),0,nullptr,&fc,0,0);
        ID3D11Buffer* f=frame.Get(),*o=object.Get(),*m=material.Get();
        context->VSSetConstantBuffers(0,1,&f);context->PSSetConstantBuffers(0,1,&f);
        context->VSSetConstantBuffers(2,1,&o);context->PSSetConstantBuffers(1,1,&m);
        context->OMSetRenderTargets(1,&rt,nullptr);
        context->IASetInputLayout(nullptr);context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        context->VSSetShader(skyVS.Get(),nullptr,0);context->PSSetShader(skyPS.Get(),nullptr,0);
        context->Draw(3,0);
        context->OMSetRenderTargets(1,&rt,depthView.Get());
        context->IASetInputLayout(layout.Get());context->VSSetShader(vs.Get(),nullptr,0);context->PSSetShader(ps.Get(),nullptr,0);
    }
    void Shape(Vec3 center,Vec3 half,Vec3 color,bool round=false,float turnX=0,bool highlight=false,bool grid=false,float angle=0,bool pine=false) {
        ObjectConstants oc;
        const auto matrix=XMMatrixScaling(half.x,half.y,half.z)*XMMatrixRotationX(turnX)*XMMatrixRotationY(angle)*XMMatrixTranslation(center.x,center.y,center.z);
        XMStoreFloat4x4(&oc.world,matrix);XMStoreFloat4x4(&oc.normalWorld,XMMatrixTranspose(XMMatrixInverse(nullptr,matrix)));
        oc.tintColor=highlight?XMFLOAT4{1.35f,1.12f,.65f,1}:XMFLOAT4{1,1,1,1};
        MaterialConstants mc;mc.baseColor={color.x,color.y,color.z,1};mc.surfaceParams={.65f,.14f,0,0};
        mc.detailParams={grid?1.f:0.f,highlight?.22f:0.f,0,0};
        context->UpdateSubresource(object.Get(),0,nullptr,&oc,0,0);context->UpdateSubresource(material.Get(),0,nullptr,&mc,0,0);
        auto& mesh=pine?cone:round?cylinder:cube;mesh.Bind(context.Get());mesh.Draw(context.Get());
    }
    void BeginHud() {ID3D11RenderTargetView* rt=target.Get();context->OMSetRenderTargets(1,&rt,nullptr);hud.Begin();}
    void Screenshot(const std::filesystem::path& path) {
        D3D11_TEXTURE2D_DESC desc{};back->GetDesc(&desc);desc.Usage=D3D11_USAGE_STAGING;
        desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.MiscFlags=0;
        ComPtr<ID3D11Texture2D> staging;Check(device->CreateTexture2D(&desc,nullptr,&staging));
        context->CopyResource(staging.Get(),back.Get());D3D11_MAPPED_SUBRESOURCE mapped{};
        Check(context->Map(staging.Get(),0,D3D11_MAP_READ,0,&mapped));
        try {
            ComPtr<IWICImagingFactory> factory;Check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
            ComPtr<IWICStream> stream;Check(factory->CreateStream(&stream));Check(stream->InitializeFromFilename(path.c_str(),GENERIC_WRITE));
            ComPtr<IWICBitmapEncoder> encoder;Check(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&encoder));
            Check(encoder->Initialize(stream.Get(),WICBitmapEncoderNoCache));ComPtr<IWICBitmapFrameEncode> image;
            Check(encoder->CreateNewFrame(&image,nullptr));Check(image->Initialize(nullptr));Check(image->SetSize(Width,Height));
            // PNG encoders may negotiate BGRA or BGR instead of the D3D RGBA
            // surface. Convert to the accepted format rather than assuming it.
            WICPixelFormatGUID format=GUID_WICPixelFormat32bppBGRA;Check(image->SetPixelFormat(&format));
            ComPtr<IWICBitmap> source;
            Check(factory->CreateBitmapFromMemory(Width,Height,GUID_WICPixelFormat32bppRGBA,
                mapped.RowPitch,mapped.RowPitch*Height,static_cast<BYTE*>(mapped.pData),&source));
            ComPtr<IWICFormatConverter> converter;Check(factory->CreateFormatConverter(&converter));
            Check(converter->Initialize(source.Get(),format,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
            Check(image->WriteSource(converter.Get(),nullptr));
            Check(image->Commit());Check(encoder->Commit());
        }catch(...){context->Unmap(staging.Get(),0);throw;}
        context->Unmap(staging.Get(),0);
    }
};

std::optional<float> RayBox(Vec3 origin,Vec3 direction,Vec3 center,Vec3 half,float reach) {
    float enter=0,exit=reach;
    const float o[]={origin.x,origin.y,origin.z},d[]={direction.x,direction.y,direction.z};
    const float c[]={center.x,center.y,center.z},h[]={half.x,half.y,half.z};
    for(int axis=0;axis<3;++axis) {
        if(std::abs(d[axis])<1e-6f){if(o[axis]<c[axis]-h[axis]||o[axis]>c[axis]+h[axis])return std::nullopt;continue;}
        float a=(c[axis]-h[axis]-o[axis])/d[axis],b=(c[axis]+h[axis]-o[axis])/d[axis];
        if(a>b)std::swap(a,b);enter=std::max(enter,a);exit=std::min(exit,b);if(enter>exit)return std::nullopt;
    }
    return enter;
}
const Vec3 bed{11,.32f,-6},sink{11,.52f,-2},table{9,.45f,-6.8f};
std::vector<GarageBox> yard(){
 auto boxes=GarageBoxes();
 // Remove the stand and its markings. Keep the three original benches.
 std::erase_if(boxes,[](auto b){return b.center.y>=0&&b.center.y<1&&std::abs(b.center.x)<2&&b.center.z>3&&b.center.z<7;});
 Vec3 timber{.34f,.15f,.065f},white{.85f,.88f,.9f};
 auto add=[&](Vec3 p,Vec3 h,Vec3 c){boxes.push_back({p,h,c});};
 for(float z:{-8.f,-.3f})add({9.2f,1.55f,z},{3.2f,1.55f,.1f},timber);
 for(float z:{-6.55f,-1.55f})add({6,1.55f,z},{.1f,1.55f,1.35f},timber);
 add({12.3f,1.55f,-4},{.1f,1.55f,4},timber);
 add({9.2f,3.2f,-4},{3.6f,.2f,4.4f},white);
 add(bed,{.85f,.32f,1.1f},{.16f,.34f,.41f});
 add(sink,{.58f,.52f,.45f},white);
 add(table,{.7f,.45f,.45f},timber);
 add({2.6f,.24f,-5},{.43f,.24f,.45f},timber);
 for(int i=1;i<8;i++)add(places[i].p+Vec3{0,2,13},{5,2,3},i==2?Vec3{.7f,.14f,.06f}:timber);
 return boxes;
}
void scenery(Renderer& r,const Valley& g,Vec3 eye,const std::vector<GarageBox>& boxes,bool driving,bool hood){
 const Vec3 snow{.78f,.85f,.94f},black{.021f,.029f,.034f},paint{.55f,.065f,.025f};
 auto nearby=[&](Vec3 p){return Length(p-eye)<700;};
 r.Shape({3000,-.17f,-4000},{5001,.15f,5001},snow);
 if(Length(eye-Vec3{2700,0,-6100})<3550)r.Shape({2700,-.03f,-6100},{2800,.045f,1500},{.04f,.2f,.35f},true);
 for(auto s:roads){
  if(distanceTo(eye,s)>680)continue;
  auto d=s.b-s.a;float a=std::atan2(d.x,d.z);
  auto mid=(s.a+s.b)*.5f;
  r.Shape(mid+Vec3{0,-.01f,0},{s.dirt?4.f:5.f,.033f,Length(d)*.5f+2},s.dirt?Vec3{.38f,.25f,.14f}:Vec3{.11f,.13f,.15f},false,0,false,false,a);
  for(float side:{-1.f,1.f})
   r.Shape(mid+rightOf(a)*side*(s.dirt?1.f:4.7f),{s.dirt?.2f:.08f,.029f,Length(d)*.5f},s.dirt?Vec3{.25f,.15f,.09f}:snow,false,0,false,false,a);
 }
 for(auto b:boxes)if(nearby(b.center))r.Shape(b.center,b.half,b.color,false,0,false,false);
 for(int i=1;i<8;i++){
  auto p=places[i].p;
  if(!nearby(p))continue;
  r.Shape(p+Vec3{0,4.12f,13},{5.4f,.12f,3.4f},snow);
  for(float x:{-3.f,0.f,3.f})r.Shape(p+Vec3{x,1.6f,9.95f},{.8f,.8f,.1f},{1,.67f,.25f});
 }
 // Sparse, deterministic spruce belts. Only draw trees near the camera.
 for(int i=int(eye.x/21)-9;i<=int(eye.x/21)+9;i++)
 for(int j=int(eye.z/21)-9;j<=int(eye.z/21)+9;j++){
  unsigned k=(unsigned(i)*73856093u)^(unsigned(j)*19349663u);
  Vec3 p{21.f*i+float(k%17),0,21.f*j+float((k>>5)%17)};
  if(k%3==0||Length(p)<18||lake(p)||nearPlace(p,22)>=0)continue;
  bool clear=true;
  for(auto s:roads)if(distanceTo(p,s)<8)clear=false;
  if(!clear)continue;
  float h=4+float(k%7);
  r.Shape(p+Vec3{0,h*.25f,0},{.22f,h*.25f,.22f},{.17f,.09f,.05f});
  for(int n=0;n<3;n++){
   float w=h*(.24f-.049f*n);
   float y=h*(.37f+.205f*n);
   r.Shape(p+Vec3{0,y,0},{w,h*.25f,w},{.02f,.083f,.076f},true,0,false,false,0,true);
   r.Shape(p+Vec3{0,y+h*.056f,0},{w*.91f,h*.225f,w*.91f},snow,true,0,false,false,0,true);
  }
 }
 if(!nearby(g.car))return;
 auto piece=[&](float x,float y,float z,Vec3 h,Vec3 c,float angle=0){
  r.Shape(g.local(x,z)+Vec3{0,y,0},h,c,false,0,false,false,g.yaw+angle);
 };
 piece(0,.43f,0,{.92f,.18f,2.13f},paint);
 piece(0,.76f,-.79f,{.92f,.17f,1.32f},paint);
 piece(0,1.64f,-.34f,{.88f,.047f,1.03f},paint);
 piece(0,.82f,-1.77f,{.9f,.16f,.38f},paint);
 piece(0,.64f,-2.163f,{.32f,.082f,.025f},{.88f,.86f,.69f});
 piece(0,.92f,2.1f,{.88f,.11f,.062f},paint);
 for(float h:{.59f,.645f,.7f,.755f})piece(0,h,2.19f,{.43f,.008f,.016f},{.5f,.5f,.48f});
 for(float side:{-1.f,1.f}){
  piece(side*.86f,.76f,1.34f,{.07f,.17f,.82f},paint);
  for(float z:{-.99f,.63f})piece(side*.83f,1.25f,z,{.042f,.37f,.042f},paint);
  piece(side*.93f,.62f,0,{.018f,.042f,2.1f},black);
  piece(side*.94f,.84f,-.66f,{.03f,.024f,.12f},black);
  piece(side*.978f,1.037f,.48f,{.135f,.075f,.045f},black);
  piece(side*.64f,.8f,-2.166f,{.23f,.08f,.025f},{.79f,.028f,.014f});
  piece(side*.81f,.68f,2.18f,{.073f,.09f,.016f},{.94f,.36f,.02f});
  for(float z:{-1.42f,1.42f}){
   r.Shape(g.local(side*.92f,z)+Vec3{0,.36f,0},{.36f,.14f,.36f},black,true,XM_PIDIV2,false,false,g.yaw+XM_PIDIV2);
   r.Shape(g.local(side*1.092f,z)+Vec3{0,.36f,0},{.085f,.014f,.085f},black,true,XM_PIDIV2,false,false,g.yaw+XM_PIDIV2);
   r.Shape(g.local(side*1.07f,z)+Vec3{0,.36f,0},{.21f,.015f,.21f},{.43f,.48f,.5f},true,XM_PIDIV2,false,false,g.yaw+XM_PIDIV2);
  }
  piece(side*.67f,.68f,2.14f,{.2f,.11f,.035f},{1,.82f,.47f});
  piece(side*.43f,1,-.76f,{.32f,.32f,.12f},black);
 }
 piece(0,.68f,2.14f,{.45f,.10f,.04f},black);
 piece(0,.33f,2.2f,{.95f,.055f,.05f},black);
 if(!hood)piece(0,1.015f,1.37f,{.86f,.055f,.82f},paint);
 else piece(0,1.62f,.70f,{.84f,.69f,.04f},paint);
 if(driving){
  piece(0,1,.54f,{.84f,.09f,.14f},black);
  piece(-.4f,1.12f,.4f,{.22f,.105f,.04f},black);
  for(float x:{-.49f,-.31f}){
   r.Shape(g.local(x,.35f)+Vec3{0,1.134f,0},{.073f,.006f,.073f},{.85f,.74f,.50f},true,XM_PIDIV2,false,false,g.yaw);
   float a=x<-.4f?g.speed*.17f:g.motor.Rpm()*.00085f;
   for(int k=0;k<11;k++)piece(x-.0055f*k*std::cos(a),1.134f+.0055f*k*std::sin(a),.34f,{.004f,.004f,.005f},paint);
  }
  for(int n=0;n<64;n++){
   float a=n*XM_2PI/64;
   piece(-.4f+.193f*std::cos(a),1.067f+.193f*std::sin(a),.245f,{.016f,.016f,.018f},black);
  }
  piece(-.4f,1.067f,.245f,{.18f,.023f,.018f},black);
  piece(-.4f,1.067f,.226f,{.058f,.042f,.018f},{.15f,.16f,.16f});
 }
}
Vec3 socket(const Valley& g,unsigned i){
 auto v=PartVisuals[i].offset;
 return g.local(-v.x*.84f,1.36f-v.z*.84f)+Vec3{0,.68f+.56f*v.y,0};
}
std::filesystem::path SavePath() {
    wchar_t local[32768]{};const DWORD length=GetEnvironmentVariableW(L"LOCALAPPDATA",local,32768);
    const auto root=length>0&&length<32768?std::filesystem::path(local):std::filesystem::current_path();
    return root/L"ExmusicGames"/L"MFC"/L"valley_v1.save";
}
ActionResult SaveGame(const Valley& game) {
    try {
        const auto path=SavePath();std::filesystem::create_directories(path.parent_path());
        auto temporary=path;temporary+=L".tmp";
        std::ofstream file(temporary,std::ios::binary|std::ios::trunc);
        bool result=game.save(file);file.flush();if(!file)return {false,"Nie udalo sie zapisac pliku."};file.close();
        if(!result||!file)return {false,"Blad zapisu"};
        if(!MoveFileExW(temporary.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            return {false,"Nie udalo sie zastapic pliku zapisu."};
        return {true,"Zapisano gre"};
    }catch(const std::exception&){return {false,"Blad dostepu do katalogu zapisu."};}
}
ActionResult LoadGame(Valley& game) {
    std::ifstream file(SavePath(),std::ios::binary);if(!file)return {false,"Brak pliku zapisu. F5 zapisuje postep."};
    return game.load(file)?ActionResult{true,"Wczytano gre"}:ActionResult{false,"Uszkodzony zapis"};
}
struct KeyState {
    std::array<bool,256> previous{},current{};
    void Update(bool active){previous=current;for(int key=0;key<256;++key)current[key]=active&&(GetAsyncKeyState(key)&0x8000)!=0;}
    bool Down(int key) const{return current[key];}
    bool Pressed(int key) const{return current[key]&&!previous[key];}
};
void Capture(HWND window,bool enabled) {
    if(enabled){RECT rect{};GetClientRect(window,&rect);POINT a{rect.left,rect.top},b{rect.right,rect.bottom};
        ClientToScreen(window,&a);ClientToScreen(window,&b);RECT clip{a.x,a.y,b.x,b.y};ClipCursor(&clip);
        while(ShowCursor(FALSE)>=0){}POINT center{int(Width/2),int(Height/2)};ClientToScreen(window,&center);SetCursorPos(center.x,center.y);
    }else{ClipCursor(nullptr);while(ShowCursor(TRUE)<0){}}
}
std::string Clip(std::string text,std::size_t length){if(text.size()>length)text.resize(length);return text;}
}

int RunGarage(HINSTANCE instance,std::wstring_view commandLine) {
    const bool smoke=commandLine.find(L"--smoke-test")!=std::wstring_view::npos;
    const bool warp=commandLine.find(L"--warp")!=std::wstring_view::npos;
    const bool assembled=smoke&&commandLine.find(L"--assembled")!=std::wstring_view::npos;
    const HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    HWND window=nullptr;bool captured=false;
    try {
        wchar_t exe[32768]{};GetModuleFileNameW(nullptr,exe,32768);
        std::filesystem::current_path(std::filesystem::path(exe).parent_path());
        WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=WindowProc;wc.lpszClassName=L"EAGE_MFC021";
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);
        constexpr DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT rect{0,0,int(Width),int(Height)};
        AdjustWindowRect(&rect,style,FALSE);window=CreateWindowW(wc.lpszClassName,L"EAGE 0.2.1 - My Frozen Car",style,
            CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
        if(!window)throw std::runtime_error("MFC window creation failed");
        Renderer renderer;renderer.Init(window,warp);
        physics::SimpleWorld world;
        auto boxes=yard();
        for(auto b:boxes)if(b.collidable)world.AddStaticBox(b.center,b.half);
        world.AddStaticBox({3000,-.6f,-4000},{5001,.58f,5001});
        Valley game;
        auto& engine=game.motor;
        std::string message="Akumulator lezy na skrzynce przy aucie.  H - pomoc";
        bool allowAutosave=true;
        if(!smoke&&std::filesystem::exists(SavePath())){
            auto result=LoadGame(game);message=result.message;allowAutosave=result.ok;
        }
        physics::CharacterController player(world,{},game.feet);
        physics::FixedStepper stepper;
        auto carBody=world.AddStaticBox(game.car+Vec3{0,.55f,0},{1,.55f,2.2f});
        bool driving=false,hood=false,help=false,map=false,flashlight=false,vsync=true,jumpPending=false;
        float yaw=-XM_PIDIV2,pitch=-.12f,notice=9;
        if(smoke){
            player.Teleport({4.3f,0,-9});yaw=-.61f;
            if(assembled){
                engine.PickUp(PartId::Battery);engine.MountHeld();
                engine.Tighten(PartId::Battery);engine.Tighten(PartId::Battery);
                if(!engine.Start())throw std::runtime_error("Ignition failed");
                driving=true;game.car={0,0,-33};game.yaw=XM_PI;game.speed=11;
                message="";yaw=game.yaw;
            }
        }
        ShowWindow(window,smoke?SW_SHOWNOACTIVATE:SW_SHOW);KeyState keys;
        auto last=std::chrono::steady_clock::now();unsigned totalFrames=0;
        MSG msg{};bool quit=false;
        while(!quit){
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT){quit=true;break;}TranslateMessage(&msg);DispatchMessageW(&msg);}
            if(quit)break;
            const auto now=std::chrono::steady_clock::now();const double rawDt=std::chrono::duration<double>(now-last).count();last=now;
            const float dt=smoke?1.f/60:float(std::min(rawDt,.05));
            const bool active=!smoke&&GetForegroundWindow()==window;keys.Update(active);
            if(!active&&captured){Capture(window,false);captured=false;}
            if(keys.Pressed(VK_ESCAPE)){if(captured){Capture(window,false);captured=false;}else{DestroyWindow(window);quit=true;continue;}}
            if(keys.Pressed(VK_F1)){captured=!captured;Capture(window,captured);}
            if(captured&&active){POINT cursor{},center{int(Width/2),int(Height/2)};GetCursorPos(&cursor);ClientToScreen(window,&center);
                yaw+=(cursor.x-center.x)*.0023f;pitch-=(cursor.y-center.y)*.0023f;SetCursorPos(center.x,center.y);}
            yaw+=(float(keys.Down(VK_RIGHT))-float(keys.Down(VK_LEFT)))*dt*1.6f;
            pitch+=(float(keys.Down(VK_UP))-float(keys.Down(VK_DOWN)))*dt*1.4f;pitch=std::clamp(pitch,-1.45f,1.45f);
            auto say=[&](std::string value){message=value;notice=4;};
            notice-=dt;
            if(keys.Pressed('M'))map=!map;
            if(keys.Pressed('H'))help=!help;
            if(keys.Pressed('F'))flashlight=!flashlight;
            if(keys.Pressed(VK_F5)){auto res=SaveGame(game);say(res.message);if(res)allowAutosave=true;}
            if(keys.Pressed(VK_F9)){
                auto res=LoadGame(game);say(res.message);
                if(res){driving=false;hood=false;allowAutosave=true;player.Teleport(game.feet);}
            }
            if(keys.Down(VK_CONTROL)&&keys.Pressed('N')){
                if(captured){Capture(window,false);captured=false;}
                int choice=MessageBoxW(window,L"Nowa gra zastapi postep przy zapisie. Tak = rozlozony R6. Nie = brakuje akumulatora.",L"My Frozen Car",MB_YESNOCANCEL|MB_DEFBUTTON3);
                if(choice!=IDCANCEL){game=Valley(choice==IDNO);player.Teleport(game.feet);driving=false;hood=false;yaw=-XM_PIDIV2;say("Nowy dzien");}
            }
            if(driving&&keys.Pressed('I')){
                if(engine.Running()&&std::abs(game.speed)>.3f)say("Zatrzymaj auto");
                else say((engine.Running()?engine.Stop():engine.Start()).message);
            }
            world.SetEnabled(carBody,!driving);
            auto extent=forward(game.yaw);
            world.SetBoxShape(carBody,game.car+Vec3{0,.50f,0},
                {std::abs(extent.z)+2.2f*std::abs(extent.x),.5f,std::abs(extent.x)+2.2f*std::abs(extent.z)});
            physics::CharacterInput movement;
            float steer=float(keys.Down('D'))-float(keys.Down('A'));
            float gas=float(keys.Down('W'))-float(keys.Down('S'));
            if(!driving)movement.moveDirWorld=physics::MakeMoveDir(steer,gas,yaw);
            movement.run=keys.Down(VK_SHIFT)&&game.tired<90&&game.hunger<95&&game.thirst<95;
            movement.crouchHeld=keys.Down(VK_CONTROL);
            jumpPending|=!driving&&keys.Pressed(VK_SPACE);
            stepper.Advance(dt,[&](float tick){
                if(!active&&!smoke)return;
                game.tick(tick,driving?gas:0,driving?steer:0,!driving||keys.Down(VK_SPACE));
                if(!driving){
                    movement.jumpPressed=jumpPending;jumpPending=false;
                    auto old=player.State().position;
                    world.Step(tick);player.Update(movement,tick);
                    if(!valid(player.State().position))player.Teleport(old);
                    game.feet=player.State().position;
                }else game.feet=game.local(-1.6f,0);
            });
            if(!driving&&player.State().position.y< -4)player.Teleport({8,0,-4});
            if(driving){yaw=game.yaw;pitch=-.139f;}
            Vec3 eye=driving?game.local(-.4f,-.29f)+Vec3{0,1.405f,0}:player.EyePosition();
            Vec3 direction=forward(yaw)*std::cos(pitch)+Vec3{0,std::sin(pitch),0};
            auto aim=[&](Vec3 p,Vec3 h){return RayBox(eye,direction,p,h,Reach).has_value();};
            std::string prompt;
            bool use=keys.Pressed('E');
            int focus=-1;
            int place=nearPlace(eye);
            bool atCar=Length(math::Horizontal(eye-game.car))<3.6f;
            auto held=engine.HeldPart();
            if(driving){
                if(keys.Pressed('E')&&std::abs(game.speed)<.25f){
                    auto exit=game.local(-1.65f,0);
                    if(!valid(exit)||Length(world.ComputePenetration(exit+Vec3{0,.93f,0},.3f,.6f,physics::kWorldMask))>.01f)exit=game.local(1.65f,0);
                    if(valid(exit)&&Length(world.ComputePenetration(exit+Vec3{0,.93f,0},.3f,.6f,physics::kWorldMask))<.01f){
                        game.speed=0;driving=false;game.feet=exit;player.Teleport(exit);
                    }else say("Brak miejsca na wyjscie");
                }
            }else{
                auto hit=world.Raycast(eye,eye+direction*Reach,physics::kWorldMask);
                float best=hit.hit?hit.fraction*Reach:Reach;
                for(unsigned i=0;i<PartCount;i++)if(engine.State(PartId(i)).location==PartLocation::OnShelf){
                    auto d=RayBox(eye,direction,game.loose[i],{.24f,.15f,.27f},best);
                    if(d&&*d<best){best=*d;focus=int(i);}
                }
                bool bay=atCar&&aim(game.local(0,1.45f)+Vec3{0,.9f,0},{1,.56f,1});
                if(held&&keys.Pressed('Q')){
                    Vec3 end=eye+direction*1.65f;
                    auto block=world.SweepCapsule(eye,end,.28f,0,physics::kWorldMask);
                    if(block.hit)end=eye+direction*std::max(0.f,block.fraction*1.65f-.05f);
                    auto floor=world.Raycast(end,end-Vec3{0,8,0},physics::kWorldMask);
                    if(floor.hit&&valid(end)&&floor.point.y<5&&floor.body!=carBody){
                        game.loose[unsigned(*held)]=floor.point+Vec3{0,.11f,0};
                        engine.ReturnHeldToShelf();say("Odlozono");
                    }else say("Znajdz miejsce na ziemi");
                }else if(!held&&focus>=0){
                    prompt="E  "+std::string(GetPartDefinition(PartId(focus)).name);
                    if(use)say(engine.PickUp(PartId(focus)).message);
                }else if(bay&&hood){
                    if(held){
                        prompt="E  Zamontuj "+std::string(GetPartDefinition(*held).name);
                        if(use)say(engine.MountHeld().message);
                    }else{
                        float nearest=Reach;
                        for(unsigned i=0;i<PartCount;i++)if(engine.State(PartId(i)).location==PartLocation::Mounted){
                            auto p=socket(game,i);
                            float t=Dot(p-eye,direction),d=Length(p-eye-direction*t);
                            if(t>0&&t<3.7f&&d<nearest){nearest=d;focus=int(i);}
                        }
                        if(focus>=0){
                            auto id=PartId(focus);auto& def=GetPartDefinition(id);
                            prompt=std::string(def.name)+"  "+std::to_string(engine.State(id).tightenedBolts)+"/"+std::to_string(def.requiredBolts)+"  LPM +  PPM -  R zdejmij";
                            if(keys.Pressed(VK_LBUTTON))say(engine.Tighten(id).message);
                            if(keys.Pressed(VK_RBUTTON))say(engine.Loosen(id).message);
                            if(keys.Pressed('R'))say(engine.Unmount(id).message);
                        }
                    }
                    prompt+="  B maska";
                }else if(atCar){
                    prompt=hood?"B  Zamknij maske":"B  Maska    E  Wsiadz";
                    if(use&&!hood&&!held){driving=true;say("I zaplon   WASD jazda   Spacja hamulec   M mapa");}
                }else if(aim(bed,{.85f,.32f,1.1f})){
                    prompt="E  Spij 8 godzin";
                    if(use){game.tired=0;game.minutes+=480;game.hunger=std::min(100.f,game.hunger+20);game.thirst=std::min(100.f,game.thirst+25);}
                }else if(aim(sink,{.58f,.52f,.45f})){
                    prompt="E  Napij sie";if(use)game.thirst=0;
                }else if(aim(table,{.7f,.45f,.45f})){
                    prompt="E  Zjedz chleb  x"+std::to_string(game.food);
                    if(use&&game.food){--game.food;game.hunger=0;}
                }else if(place>0){
                    const char* labels[]={"","Sklep - 2 chleby / 4 CHF","Stacja - 10 L / 10 CHF","Mechanik - oddaj paczke","Zlom","Tartak","Zaklad - odbierz paczke","Cmentarz"};
                    prompt=labels[place];if(place==1||place==2||place==3||place==6){
                        prompt+="   E";
                        if(use){
                            if(place==2&&nearPlace(game.car)!=2)say("Podjedz samochodem");
                            else say(game.service(place));
                        }
                    }
                }
                if(atCar&&keys.Pressed('B')&&!driving)hood=!hood;
                for(unsigned i=0;i<3;i++)if(aim({3.4f+i*.54f,.3f,-1},{.2f,.32f,.2f})){
                    prompt=i==0?"E  Olej":i==1?"E  Diesel":"E  Chlodziwo";
                    if(use&&!held){
                        if(Length(game.car-Vec3{0,0,-4})>7)say("Podjedz do domu");
                        else{
                            auto f=engine.Fluids();if(i==0)f.oil=true;if(i==1)f.diesel=true;if(i==2)f.coolant=true;
                            auto res=engine.SetFluids(f);if(i==1&&res&&game.fuel==0)game.fuel=3;say(res.message);
                        }
                    }
                }
            }
            renderer.Begin(eye,direction,flashlight);
            scenery(renderer,game,eye,boxes,driving,hood);
            for(unsigned i=0;i<3;i++)if(Length(eye)<100)renderer.Shape({3.4f+i*.54f,.3f,-1},{.18f,.3f,.15f},{.9f-.4f*i,.32f,.12f+.35f*i});
            for(unsigned i=0;i<PartCount;i++){
                auto st=engine.State(PartId(i)).location;
                auto v=PartVisuals[i];
                auto p=game.loose[i];float size=.55f,angle=0;
                if(st==PartLocation::Mounted){
                    if(!hood)continue;
                    p=socket(game,i);size=.6f;angle=game.yaw+XM_PI;
                }else if(st==PartLocation::Held){
                    p=eye+direction*.9f+rightOf(yaw)*.34f+Vec3{0,-.26f,0};size=.39f;angle=yaw;
                }else p.y+=size*(v.turnX!=0?v.half.z:v.half.y)-(i==23&&p.y==.63f?.15f:p.y==1.05f?.15f:.11f);
                if(Length(p-eye)<130)renderer.Shape(p,v.half*size,v.color,v.cylinder,v.turnX,focus==int(i),false,angle);
                if(st==PartLocation::Mounted&&focus==int(i))renderer.Shape({p.x,1.1f,p.z},{.028f,.03f,.028f},{1,.68f,.12f});
            }
            renderer.BeginHud();auto& hud=renderer.hud;
            auto line=[&](float x,float y,std::string str){
                hud.Rect(x-8,y-7,16+float(str.size())*9,25,.03f,.055f,.072f);
                hud.Text(x,y,1.5f,str,.94f,.87f,.68f);
            };
            int t=int(game.minutes)%1440;
            line(24,22,std::to_string(t/60)+":"+(t%60<10?"0":"")+std::to_string(t%60)+"   "+std::to_string(game.cash)+" CHF"+(game.parcel?"   PACZKA":""));
            if(!driving)hud.Rect(638,358,4,4,1,.8f,.45f);
            if(driving)line(790,660,std::to_string(int(game.speed*3.6f))+" KM/H   "+std::to_string(int(engine.Rpm()))+" RPM   "+std::to_string(int(std::round(game.fuel)))+" L");
            if(!prompt.empty())line(640-float(prompt.size())*4.5f,555,prompt);
            if(notice>0)line(24,610,message);
            if(engine.HeldPart())line(24,650,std::string(GetPartDefinition(*engine.HeldPart()).name)+"  Q odloz");
            if(help||std::max({game.hunger,game.thirst,game.tired})>85)line(24,56,"Glod "+std::to_string(int(game.hunger))+"   Pragnienie "+std::to_string(int(game.thirst))+"   Zmeczenie "+std::to_string(int(game.tired)));
            if(help){
                line(24,96,"WASD ruch  F1 mysz  Strzalki widok  E uzyj  Q odloz");
                line(24,126,"B maska  LPM dokrec  PPM odkrec  R demontaz");
                line(24,156,"I zaplon w aucie  Spacja hamulec  E wyjdz po zatrzymaniu");
                line(24,186,"M mapa  F5 zapis  F9 odczyt  Ctrl+N nowa gra  H pomoc");
            }
            if(map){
                hud.Rect(300,30,680,650,.05f,.12f,.14f);
                auto dot=[&](Vec3 p,float w,Vec3 c){hud.Rect(455+p.x*.058f-w/2,584+p.z*.058f-w/2,w,w,c.x,c.y,c.z);};
                for(int i=-160;i<=160;i+=3)for(int j=-86;j<=86;j+=3){
                    Vec3 p{2700+i/.058f,0,-6100+j/.058f};if(lake(p))dot(p,3,{.08f,.32f,.48f});
                }
                for(auto s:roads)for(int k=0;k<=100;k++)dot(math::Lerp(s.a,s.b,k*.01f),3,s.dirt?Vec3{.7f,.5f,.3f}:Vec3{.95f,.95f,.92f});
                for(auto poi:places){dot(poi.p,7,{1,.68f,.2f});line(432+poi.p.x*.058f,560+poi.p.z*.058f,poi.name);}
                dot(game.car,10,{1,.17f,.12f});dot(eye,5,{.25f,1,.54f});
                for(int k=1;k<=15;k++)dot(eye+forward(yaw)*(k*18.f),2,{.25f,1,.54f});
                line(360,636,"Zielony - Ty    Czerwony - Auto    M - zamknij");
            }
            hud.Draw(renderer.context.Get());++totalFrames;
            if(smoke&&totalFrames==12){renderer.Screenshot(assembled?L"mfc_assembled.png":L"mfc_garage.png");quit=true;}
            Check(renderer.swap->Present(smoke?0:(vsync?1:0),0));
        }
        if(!smoke&&allowAutosave){const auto result=SaveGame(game);if(!result)MessageBoxA(nullptr,result.message.c_str(),"MFC - zapis nieudany",MB_OK|MB_ICONWARNING);}
        if(captured)Capture(window,false);if(IsWindow(window))DestroyWindow(window);
        if(SUCCEEDED(com))CoUninitialize();return 0;
    }catch(const std::exception& error){
        if(captured)Capture(window,false);std::ofstream("mfc_error.log")<<error.what()<<'\n';
        if(!smoke)MessageBoxA(window,error.what(),"EAGE MFC error",MB_OK|MB_ICONERROR);
        if(IsWindow(window))DestroyWindow(window);if(SUCCEEDED(com))CoUninitialize();return 1;
    }
}
}
