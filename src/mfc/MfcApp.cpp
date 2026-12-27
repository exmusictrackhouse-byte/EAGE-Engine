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
    Mesh cube,cylinder;TextHud hud;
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
            XMMatrixPerspectiveFovLH(XM_PIDIV4,float(Width)/Height,.035f,150));
        fc.cameraPos={eye.x,eye.y,eye.z,flashlight?1.f:0.f};fc.sunDirIntensity={.35f,-.9f,.3f,.62f};
        fc.sunColor={.82f,.9f,1,.28f};fc.fogColorStart={.3f,.4f,.48f,35};fc.fogParams={105,1,1,0};
        fc.flashDirection={direction.x,direction.y,direction.z,15};context->UpdateSubresource(frame.Get(),0,nullptr,&fc,0,0);
        ID3D11Buffer* f=frame.Get(),*o=object.Get(),*m=material.Get();
        context->VSSetConstantBuffers(0,1,&f);context->PSSetConstantBuffers(0,1,&f);
        context->VSSetConstantBuffers(2,1,&o);context->PSSetConstantBuffers(1,1,&m);
    }
    void Shape(Vec3 center,Vec3 half,Vec3 color,bool round=false,float turnX=0,bool highlight=false,bool grid=false) {
        ObjectConstants oc;
        const auto matrix=XMMatrixScaling(half.x,half.y,half.z)*XMMatrixRotationX(turnX)*XMMatrixTranslation(center.x,center.y,center.z);
        XMStoreFloat4x4(&oc.world,matrix);XMStoreFloat4x4(&oc.normalWorld,XMMatrixTranspose(XMMatrixInverse(nullptr,matrix)));
        oc.tintColor=highlight?XMFLOAT4{1.35f,1.12f,.65f,1}:XMFLOAT4{1,1,1,1};
        MaterialConstants mc;mc.baseColor={color.x,color.y,color.z,1};mc.surfaceParams={.65f,.14f,0,0};
        mc.detailParams={grid?1.f:0.f,highlight?.22f:0.f,0,0};
        context->UpdateSubresource(object.Get(),0,nullptr,&oc,0,0);context->UpdateSubresource(material.Get(),0,nullptr,&mc,0,0);
        auto& mesh=round?cylinder:cube;mesh.Bind(context.Get());mesh.Draw(context.Get());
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
enum class TargetKind {None,Part,Stand,Fluid};
struct Target {TargetKind kind=TargetKind::None;unsigned index=0;float distance=Reach;};
constexpr Vec3 FluidPosition(unsigned index){return {2.7f+float(index)*.55f,.28f,1.2f};}
Target FindTarget(const physics::IPhysicsWorld& world,const EngineAssembly& engine,Vec3 eye,Vec3 direction) {
    Target result;const auto blocker=world.Raycast(eye,eye+direction*Reach,physics::kWorldMask);
    if(blocker.hit)result.distance=blocker.fraction*Reach;
    auto consider=[&](TargetKind kind,unsigned index,Vec3 center,Vec3 half){
        const auto distance=RayBox(eye,direction,center,half,result.distance);
        if(distance&&*distance<result.distance){result={kind,index,*distance};}
    };
    for(unsigned i=0;i<PartCount;++i)if(engine.State(static_cast<PartId>(i)).location==PartLocation::OnShelf)
        consider(TargetKind::Part,i,GaragePartSlots()[i],{.26f,.17f,.32f});
    consider(TargetKind::Stand,0,{0,1.38f,5},{1.0f,.45f,.92f});
    for(unsigned i=0;i<3;++i)consider(TargetKind::Fluid,i,FluidPosition(i),{.19f,.28f,.17f});
    return result;
}

std::filesystem::path SavePath() {
    wchar_t local[32768]{};const DWORD length=GetEnvironmentVariableW(L"LOCALAPPDATA",local,32768);
    const auto root=length>0&&length<32768?std::filesystem::path(local):std::filesystem::current_path();
    return root/L"ExmusicGames"/L"MFC"/L"garage_v1.save";
}
ActionResult SaveGame(const EngineAssembly& engine) {
    try {
        const auto path=SavePath();std::filesystem::create_directories(path.parent_path());
        auto temporary=path;temporary+=L".tmp";
        std::ofstream file(temporary,std::ios::binary|std::ios::trunc);
        auto result=engine.Save(file);file.flush();if(!file)return {false,"Nie udalo sie zapisac pliku."};file.close();
        if(!result)return result;
        if(!MoveFileExW(temporary.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
            return {false,"Nie udalo sie zastapic pliku zapisu."};
        return {true,"Zapisano montaz. F9 wczytuje zapis."};
    }catch(const std::exception&){return {false,"Blad dostepu do katalogu zapisu."};}
}
ActionResult LoadGame(EngineAssembly& engine) {
    std::ifstream file(SavePath(),std::ios::binary);if(!file)return {false,"Brak pliku zapisu. F5 zapisuje postep."};
    return engine.Load(file);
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
        WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=WindowProc;wc.lpszClassName=L"EAGE_MFC020";
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);
        constexpr DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;RECT rect{0,0,int(Width),int(Height)};
        AdjustWindowRect(&rect,style,FALSE);window=CreateWindowW(wc.lpszClassName,L"EAGE 0.2.0 - MFC Garage Prototype",style,
            CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,instance,nullptr);
        if(!window)throw std::runtime_error("MFC window creation failed");
        Renderer renderer;renderer.Init(window,warp);
        physics::SimpleWorld world;LoadGarageCollision(world);
        physics::CharacterController player(world,{},GarageSpawn());physics::FixedStepper stepper;
        EngineAssembly engine;PartId selected=PartId::Block;std::string message="Podnies blok R6 z lewego stolu i przenies go na stojak.";
        bool messageOk=true,allowAutosave=true;
        if(!smoke&&std::filesystem::exists(SavePath())){auto result=LoadGame(engine);message=result.message;messageOk=result.ok;allowAutosave=result.ok;}
        if(assembled){for(const auto& part:GetPartDefinitions()){if(!engine.PickUp(part.id)||!engine.MountHeld())throw std::runtime_error("Smoke assembly failed");
                for(unsigned bolt=0;bolt<part.requiredBolts;++bolt)if(!engine.Tighten(part.id))throw std::runtime_error("Smoke bolts failed");}
            if(!engine.SetFluids({true,true,true})||!engine.Start())throw std::runtime_error("Smoke start failed");}
        float yaw=0,pitch=0;bool flashlight=false,checklist=true,cutaway=false,vsync=true,jumpPending=false;
        if(smoke){player.Teleport({2.0f,0,2.1f});yaw=-.53f;pitch=-.10f;}
        ShowWindow(window,smoke?SW_SHOWNOACTIVATE:SW_SHOW);KeyState keys;
        auto last=std::chrono::steady_clock::now();double fpsTime=0;unsigned fpsFrames=0,totalFrames=0;int fps=0;
        MSG msg{};bool quit=false;
        auto action=[&](ActionResult result){message=std::move(result.message);messageOk=result.ok;};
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
            physics::CharacterInput movement;
            movement.moveDirWorld=physics::MakeMoveDir(float(keys.Down('D'))-float(keys.Down('A')),float(keys.Down('W'))-float(keys.Down('S')),yaw);
            movement.run=keys.Down(VK_SHIFT);movement.crouchHeld=keys.Down(VK_CONTROL);
            jumpPending|=keys.Pressed(VK_SPACE);
            stepper.Advance(dt,[&](float tick){movement.jumpPressed=jumpPending;jumpPending=false;world.Step(tick);player.Update(movement,tick);engine.Update(tick,keys.Down('T')?1.f:0.f);});
            if(player.State().position.y < -5||keys.Pressed(VK_HOME))player.Teleport(GarageSpawn());
            const Vec3 eye=player.EyePosition();const Vec3 direction{std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)};
            const auto target=FindTarget(world,engine,eye,direction);
            if(keys.Pressed(VK_TAB))checklist=!checklist;if(keys.Pressed('X'))cutaway=!cutaway;
            if(keys.Pressed('F'))flashlight=!flashlight;if(keys.Pressed(VK_F4))vsync=!vsync;
            auto cycle=[&](int directionStep){int index=static_cast<int>(selected);
                for(unsigned i=0;i<PartCount;++i){index=(index+directionStep+int(PartCount))%int(PartCount);
                    if(engine.State(static_cast<PartId>(index)).location==PartLocation::Mounted){selected=static_cast<PartId>(index);break;}}};
            if(keys.Pressed(VK_OEM_4))cycle(-1);if(keys.Pressed(VK_OEM_6))cycle(1);
            if(keys.Pressed('Q'))action(engine.ReturnHeldToShelf());
            if(keys.Pressed('E')){
                if(target.kind==TargetKind::Part)action(engine.PickUp(static_cast<PartId>(target.index)));
                else if(target.kind==TargetKind::Stand){const auto held=engine.HeldPart();auto result=engine.MountHeld();if(result&&held)selected=*held;action(result);}
                else if(target.kind==TargetKind::Fluid){auto fluids=engine.Fluids();if(target.index==0)fluids.oil=true;
                    if(target.index==1)fluids.diesel=true;if(target.index==2)fluids.coolant=true;action(engine.SetFluids(fluids));}
            }
            if(target.kind==TargetKind::Stand){
                if(keys.Pressed(VK_LBUTTON))action(engine.Tighten(selected));
                if(keys.Pressed(VK_RBUTTON))action(engine.Loosen(selected));
                if(keys.Pressed('R'))action(engine.Unmount(selected));
                if(keys.Pressed('I'))action(engine.Running()?engine.Stop():engine.Start());
            }else if(keys.Pressed('I'))action({false,"Podejdz do stojaka i skieruj celownik na silnik."});
            if(keys.Pressed(VK_F5)){auto result=SaveGame(engine);if(result)allowAutosave=true;action(result);}
            if(keys.Pressed(VK_F9)){auto result=LoadGame(engine);if(result)allowAutosave=true;action(result);}
            if(keys.Down(VK_CONTROL)&&keys.Pressed('N')){
                if(captured){Capture(window,false);captured=false;}
                if(MessageBoxW(window,L"Rozpoczac montaz od nowa? Poprzedni postep zostanie zastapiony przy zapisie.",L"Nowy montaz MFC",MB_YESNO|MB_DEFBUTTON2)==IDYES){
                    engine=EngineAssembly{};selected=PartId::Block;action({true,"Nowy montaz. Zacznij od bloku R6."});}}
            fpsTime+=rawDt;++fpsFrames;if(fpsTime>=.5){fps=int(std::lround(fpsFrames/fpsTime));fpsTime=0;fpsFrames=0;}

            renderer.Begin(eye,direction,flashlight);
            for(const auto& box:GarageBoxes())renderer.Shape(box.center,box.half,box.color,false,0,false,box.center.y<0);
            // Snow beyond the concrete yard and three simple ceiling light strips.
            renderer.Shape({0,-.2f,3},{60,.04f,60},{.73f,.80f,.84f});
            for(float z:{3.f,7.f,10.f})renderer.Shape({0,3.21f,z},{1.1f,.025f,.12f},{.95f,.89f,.72f},false,0,true);
            for(unsigned i=0;i<PartCount;++i){
                const auto id=static_cast<PartId>(i);const auto& visual=PartVisuals[i];const auto state=engine.State(id);
                if(state.location==PartLocation::Mounted&&cutaway&&(id==PartId::Block||id==PartId::OilPan||id==PartId::CylinderHead||id==PartId::ValveCover))continue;
                const bool mounted=state.location==PartLocation::Mounted,held=state.location==PartLocation::Held;
                Vec3 position=mounted?EngineOrigin()+visual.offset:GaragePartSlots()[i];float scale=mounted?1.f:.55f;
                if(!mounted&&!held)position.y=GarageWorkSurfaceHeight()+scale*(
                    std::abs(std::cos(visual.turnX))*visual.half.y+std::abs(std::sin(visual.turnX))*visual.half.z);
                if(held){const Vec3 right{std::cos(yaw),0,-std::sin(yaw)};position=eye+direction*.9f+right*.34f+Vec3{0,-.34f,0};scale=.45f;}
                const bool highlighted=mounted?(target.kind==TargetKind::Stand&&selected==id):(target.kind==TargetKind::Part&&target.index==i);
                renderer.Shape(position,visual.half*scale,visual.color,visual.cylinder,visual.turnX,highlighted);
                if(mounted&&id==PartId::Block)for(int rib=0;rib<6;++rib)
                    renderer.Shape(EngineOrigin()+Vec3{0,0,-.5f+rib*.2f},{.285f,.18f,.018f},{.12f,.23f,.25f});
            }
            const std::array<Vec3,3> fluidColors{{{.84f,.57f,.12f},{.57f,.22f,.10f},{.12f,.40f,.66f}}};
            for(unsigned i=0;i<3;++i){renderer.Shape(FluidPosition(i),{.18f,.27f,.15f},fluidColors[i],false,0,target.kind==TargetKind::Fluid&&target.index==i);
                renderer.Shape(FluidPosition(i)+Vec3{0,.3f,0},{.06f,.04f,.05f},{.06f,.07f,.07f});}

            renderer.BeginHud();auto& hud=renderer.hud;
            hud.Rect(14,14,536,74,.035f,.055f,.065f);hud.Rect(14,14,5,74,.83f,.49f,.16f);
            hud.Text(30,26,2.7f,"MY FROZEN CAR / GARAZ");hud.Text(30,57,1.45f,"EAGE 0.2.0   R6 DIESEL   PROTOTYP MONTAZU",.63f,.78f,.82f);
            hud.Rect(14,99,460,99,.04f,.06f,.07f);hud.Text(26,111,1.4f,"WASD RUCH / MYSZ F1 / STRZALKI WIDOK");
            hud.Text(26,132,1.4f,"E PODNIES-MONTUJ / Q ODLOZ / TAB LISTA");
            hud.Text(26,153,1.4f,"LPM DOKREC / PPM ODKREC / R ZDEMONTUJ");
            hud.Text(26,174,1.4f,"[ ] WYBIERZ CZESC / X PRZEKROJ / I START");
            hud.Rect(14,209,424,54,.04f,.06f,.07f);hud.Text(26,221,1.4f,"F5 ZAPIS / F9 WCZYTAJ / T GAZ TESTOWY");
            hud.Text(26,242,1.4f,"F LATARKA / HOME POWROT / ESC KURSOR-WYJSCIE");
            if(checklist){
                hud.Rect(906,14,360,584,.03f,.05f,.06f);hud.Text(920,28,2,"MONTAZ R6");
                hud.Text(920,55,1.4f,"GOTOWE "+std::to_string(engine.FullyTightenedCount())+" / 24",.9f,.65f,.28f);
                for(unsigned i=0;i<PartCount;++i){const auto id=static_cast<PartId>(i);const auto& part=GetPartDefinition(id);const auto& state=engine.State(id);
                    const bool ready=engine.IsFullyTightened(id);const float y=83+float(i)*19;
                    if(selected==id)hud.Rect(916,y-4,340,17,.14f,.18f,.18f);
                    const std::string prefix=ready?"+ ":state.location==PartLocation::Mounted?"> ":state.location==PartLocation::Held?"H ":"- ";
                    hud.Text(921,y,1.35f,Clip(prefix+part.name,34),ready?.46f:.86f,ready?.87f:.86f,ready?.57f:.84f);
                    if(state.location==PartLocation::Mounted)hud.Text(1193,y,1.25f,std::to_string(state.tightenedBolts)+"/"+std::to_string(part.requiredBolts),.92f,.64f,.30f);
                }
                hud.Text(920,551,1.3f,"[ ] WYBOR ZAMONTOWANEJ CZESCI",.58f,.73f,.77f);
                hud.Text(920,575,1.3f,"TAB UKRYWA LISTE",.58f,.73f,.77f);
            }
            hud.Rect(14,610,1252,96,.03f,.05f,.06f);
            std::string prompt="Podejdz do czesci lub stojaka. Zasieg interakcji: 2.8 m.";
            if(target.kind==TargetKind::Part)prompt="E PODNIES: "+std::string(GetPartDefinition(static_cast<PartId>(target.index)).name);
            if(target.kind==TargetKind::Stand){const auto& state=engine.State(selected);const auto& def=GetPartDefinition(selected);
                prompt=engine.HeldPart()?"E ZAMONTUJ: "+std::string(GetPartDefinition(*engine.HeldPart()).name):
                    "STOJAK: "+std::string(def.name)+"  SRUBY "+std::to_string(state.tightenedBolts)+"/"+std::to_string(def.requiredBolts);}
            if(target.kind==TargetKind::Fluid)prompt=std::string("E UZUPELNIJ: ")+(target.index==0?"OLEJ SILNIKOWY":target.index==1?"DIESEL":"CHLODZIWO");
            hud.Text(30,624,1.8f,Clip(prompt,108),.97f,.76f,.40f);
            hud.Text(30,650,1.5f,Clip(message,128),messageOk?.68f:1.f,messageOk?.86f:.48f,messageOk?.75f:.38f);
            const auto fluids=engine.Fluids();std::string status="OLEJ "+std::string(fluids.oil?"OK":"BRAK")+"  DIESEL "+(fluids.diesel?"OK":"BRAK")+
                "  CHLODZIWO "+(fluids.coolant?"OK":"BRAK")+"  RPM "+std::to_string(int(engine.Rpm()))+"  FPS "+std::to_string(fps);
            if(cutaway)status+="  PRZEKROJ ON";hud.Text(30,680,1.45f,status,.59f,.75f,.81f);
            const bool hasTarget=target.kind!=TargetKind::None;const float green=hasTarget?.85f:.94f;
            hud.Rect(632,359,16,2,1,green,hasTarget?.25f:.94f);hud.Rect(639,352,2,16,1,green,hasTarget?.25f:.94f);
            hud.Draw(renderer.context.Get());++totalFrames;
            if(smoke&&totalFrames==12){renderer.Screenshot(assembled?L"mfc_assembled.png":L"mfc_garage.png");quit=true;}
            Check(renderer.swap->Present(smoke?0:(vsync?1:0),0));
        }
        if(!smoke&&allowAutosave){const auto result=SaveGame(engine);if(!result)MessageBoxA(nullptr,result.message.c_str(),"MFC - zapis nieudany",MB_OK|MB_ICONWARNING);}
        if(captured)Capture(window,false);if(IsWindow(window))DestroyWindow(window);
        if(SUCCEEDED(com))CoUninitialize();return 0;
    }catch(const std::exception& error){
        if(captured)Capture(window,false);std::ofstream("mfc_error.log")<<error.what()<<'\n';
        if(!smoke)MessageBoxA(window,error.what(),"EAGE MFC error",MB_OK|MB_ICONERROR);
        if(IsWindow(window))DestroyWindow(window);if(SUCCEEDED(com))CoUninitialize();return 1;
    }
}
}
