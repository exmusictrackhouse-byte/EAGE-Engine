#include <windows.h>
#include <d3dcompiler.h>
#include <DirectXMath.h>
#include <filesystem>
#include <vector>
#include <stdexcept>
#include <chrono>
#include <cmath>
#include <algorithm>
#include "graphics/Mesh.h"
#include "graphics/FpsHud.h"
#include "graphics/PerformanceDetector.h"
#include "import/Sectors.h"
#include "physics/SimpleWorld.h"
#include "physics/CharacterController.h"
#include "physics/CameraTPP.h"
#include "AsylumCollision.h"
#include "AsylumLights.h"
#include <array>
#include <iterator>
#include <limits>
#include "graphics/Texture2D.h"
#include "import/ObjImport.h"
#include "import/TextureWic.h"
using namespace DirectX; using namespace eage::graphics; using Microsoft::WRL::ComPtr;
void check(HRESULT h){if(FAILED(h))throw std::runtime_error("DirectX initialization/render error: "+std::to_string((unsigned)h));}
LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){if(m==WM_DESTROY){PostQuitMessage(0);return 0;}if(m==WM_KEYDOWN&&a==VK_ESCAPE){DestroyWindow(w);return 0;}return DefWindowProcW(w,m,a,b);}
struct LightConstants{DirectX::XMFLOAT4 posRadius[6]{}; DirectX::XMFLOAT4 colorPower[6]{}; DirectX::XMFLOAT4 control{}; DirectX::XMFLOAT4X4 shadowVP{};};
static_assert(sizeof(LightConstants)%16==0);
struct Batch{Mesh mesh; Texture2D texture, normal; MaterialConstants mat; std::vector<eage::assets::Sector> sectors;};
template<class T> ComPtr<ID3D11Buffer> cb(ID3D11Device* d){D3D11_BUFFER_DESC b{};b.ByteWidth=sizeof(T);b.Usage=D3D11_USAGE_DEFAULT;b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;ComPtr<ID3D11Buffer> r;check(d->CreateBuffer(&b,nullptr,&r));return r;}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int){HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);try{
wchar_t exe[32768];GetModuleFileNameW(nullptr,exe,32768);std::filesystem::current_path(std::filesystem::path(exe).parent_path());
WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=proc;wc.lpszClassName=L"EAGE019";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);RECT rect{0,0,1280,720};DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;AdjustWindowRect(&rect,style,FALSE);HWND w=CreateWindowW(wc.lpszClassName,L"EAGE 0.1.9 - Asylum Cinematic Graphics",style,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,inst,nullptr);if(!w)throw std::runtime_error("Window creation failed");
DXGI_SWAP_CHAIN_DESC sd{};sd.BufferDesc.Width=1280;sd.BufferDesc.Height=720;sd.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=1;sd.OutputWindow=w;sd.Windowed=TRUE;ComPtr<ID3D11Device>d;ComPtr<ID3D11DeviceContext>c;ComPtr<IDXGISwapChain>s;D3D_FEATURE_LEVEL fl=D3D_FEATURE_LEVEL_11_0;check(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,&fl,1,D3D11_SDK_VERSION,&sd,&s,&d,nullptr,&c));
ComPtr<ID3D11Texture2D> back,depth;ComPtr<ID3D11RenderTargetView>rt;ComPtr<ID3D11DepthStencilView>ds;check(s->GetBuffer(0,IID_PPV_ARGS(back.GetAddressOf())));check(d->CreateRenderTargetView(back.Get(),nullptr,&rt));D3D11_TEXTURE2D_DESC dd{};dd.Width=1280;dd.Height=720;dd.MipLevels=dd.ArraySize=1;dd.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;dd.SampleDesc.Count=1;dd.BindFlags=D3D11_BIND_DEPTH_STENCIL;check(d->CreateTexture2D(&dd,nullptr,&depth));check(d->CreateDepthStencilView(depth.Get(),nullptr,&ds));
// Linear HDR scene; swap chain remains standard SDR for older GPUs.
ComPtr<ID3D11Texture2D> hdrTex;ComPtr<ID3D11RenderTargetView> hdrRT;ComPtr<ID3D11ShaderResourceView> hdrSRV;
D3D11_TEXTURE2D_DESC hd=dd;hd.Format=DXGI_FORMAT_R16G16B16A16_FLOAT;hd.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
check(d->CreateTexture2D(&hd,nullptr,&hdrTex));check(d->CreateRenderTargetView(hdrTex.Get(),nullptr,&hdrRT));check(d->CreateShaderResourceView(hdrTex.Get(),nullptr,&hdrSRV));

ComPtr<ID3DBlob> vb,pb,err;auto compileShader=[&](const wchar_t* path,const char* profile,ComPtr<ID3DBlob>& code){err.Reset();HRESULT hr=D3DCompileFromFile(path,nullptr,nullptr,"main",profile,0,0,code.GetAddressOf(),err.GetAddressOf());if(FAILED(hr)&&err)throw std::runtime_error(std::string(static_cast<const char*>(err->GetBufferPointer()),err->GetBufferSize()));check(hr);};compileShader(L"shaders/BasicVS.hlsl","vs_5_0",vb);compileShader(L"shaders/BasicPS.hlsl","ps_5_0",pb);ComPtr<ID3D11VertexShader>vs;ComPtr<ID3D11PixelShader>ps;check(d->CreateVertexShader(vb->GetBufferPointer(),vb->GetBufferSize(),nullptr,&vs));check(d->CreatePixelShader(pb->GetBufferPointer(),pb->GetBufferSize(),nullptr,&ps));D3D11_INPUT_ELEMENT_DESC il[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},{"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},{"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0}};ComPtr<ID3D11InputLayout>layout;check(d->CreateInputLayout(il,3,vb->GetBufferPointer(),vb->GetBufferSize(),&layout));
ComPtr<ID3DBlob> fullCode,skyCode,postCode;compileShader(L"shaders/FullscreenVS.hlsl","vs_5_0",fullCode);compileShader(L"shaders/NightSkyPS.hlsl","ps_5_0",skyCode);compileShader(L"shaders/CinematicPS.hlsl","ps_5_0",postCode);
ComPtr<ID3D11VertexShader> fullVS;ComPtr<ID3D11PixelShader> skyPS,postPS;
check(d->CreateVertexShader(fullCode->GetBufferPointer(),fullCode->GetBufferSize(),nullptr,&fullVS));
check(d->CreatePixelShader(skyCode->GetBufferPointer(),skyCode->GetBufferSize(),nullptr,&skyPS));
check(d->CreatePixelShader(postCode->GetBufferPointer(),postCode->GetBufferSize(),nullptr,&postPS));

D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;ComPtr<ID3D11RasterizerState>rs;check(d->CreateRasterizerState(&rd,&rs));D3D11_SAMPLER_DESC ss{};ss.Filter=D3D11_FILTER_ANISOTROPIC;ss.MaxAnisotropy=4;ss.AddressU=ss.AddressV=ss.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;ss.ComparisonFunc=D3D11_COMPARISON_NEVER;ss.MaxLOD=D3D11_FLOAT32_MAX;ComPtr<ID3D11SamplerState>sam;check(d->CreateSamplerState(&ss,&sam));
constexpr UINT shadowSize=1024; ComPtr<ID3D11Texture2D> shadowTex; ComPtr<ID3D11DepthStencilView> shadowDS; ComPtr<ID3D11ShaderResourceView> shadowSRV; ComPtr<ID3D11SamplerState> shadowSampler;
D3D11_TEXTURE2D_DESC shadowDesc{};shadowDesc.Width=shadowDesc.Height=shadowSize;shadowDesc.MipLevels=shadowDesc.ArraySize=1;shadowDesc.Format=DXGI_FORMAT_R32_TYPELESS;shadowDesc.SampleDesc.Count=1;shadowDesc.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;
check(d->CreateTexture2D(&shadowDesc,nullptr,&shadowTex));D3D11_DEPTH_STENCIL_VIEW_DESC shd{};shd.Format=DXGI_FORMAT_D32_FLOAT;shd.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;check(d->CreateDepthStencilView(shadowTex.Get(),&shd,&shadowDS));D3D11_SHADER_RESOURCE_VIEW_DESC shr{};shr.Format=DXGI_FORMAT_R32_FLOAT;shr.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;shr.Texture2D.MipLevels=1;check(d->CreateShaderResourceView(shadowTex.Get(),&shr,&shadowSRV));D3D11_SAMPLER_DESC shs{};shs.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;shs.AddressU=shs.AddressV=shs.AddressW=D3D11_TEXTURE_ADDRESS_BORDER;shs.BorderColor[0]=shs.BorderColor[1]=shs.BorderColor[2]=shs.BorderColor[3]=1;shs.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;shs.MaxLOD=D3D11_FLOAT32_MAX;check(d->CreateSamplerState(&shs,&shadowSampler));
FpsHud hud;hud.Init(d.Get()); PerformanceDetector perf;perf.Initialize(d.Get());
auto frame=cb<FrameConstants>(d.Get());auto lightBuffer=cb<LightConstants>(d.Get());auto material=cb<MaterialConstants>(d.Get());auto object=cb<ObjectConstants>(d.Get());ObjectConstants oc;XMStoreFloat4x4(&oc.world,XMMatrixIdentity());XMStoreFloat4x4(&oc.normalWorld,XMMatrixIdentity());c->UpdateSubresource(object.Get(),0,nullptr,&oc,0,0);
auto model=eage::assets::LoadObj("assets/asylum_v04/asylum_v04_world.obj");std::vector<Batch> batches;for(auto& [name,p]:model.parts){Batch b;b.sectors=eage::assets::BuildSectors(p);std::vector<VertexStandard> v;for(auto& x:p.vertices)v.push_back({{x.p[0],x.p[1],x.p[2]},{x.n[0],x.n[1],x.n[2]},{x.uv[0],x.uv[1]}});if(!b.mesh.Create(d.Get(),v,p.indices))throw std::runtime_error("Mesh upload failed");auto& m=model.materials.at(name);b.mat.baseColor={m.color[0],m.color[1],m.color[2],m.opacity};if(name=="lamp")b.mat.surfaceParams.z=1.5f;if(m.texture.empty()){if(!b.texture.CreateSolidColor(d.Get(),255,255,255))throw std::runtime_error("Fallback texture failed");}else if(!eage::assets::LoadPng(d.Get(),m.texture,b.texture))throw std::runtime_error("Texture load failed: "+m.texture.string());
auto normalPath=m.texture.parent_path()/(m.texture.stem().wstring()+L"_normal.png");
if(!m.texture.empty() && std::filesystem::is_regular_file(normalPath)){
 if(!eage::assets::LoadPng(d.Get(),normalPath,b.normal,false))throw std::runtime_error("Normal map load failed");
}else if(!b.normal.CreateSolidColor(d.Get(),128,128,255,255,false))throw std::runtime_error("Flat normal map failed");
if(name=="floor_tile"||name=="medical_tile"||name=="wet_tile"){b.mat.surfaceParams.x=.36f;b.mat.surfaceParams.y=.18f;}
else if(name=="ward_floor"||name=="upper_floor"){b.mat.surfaceParams.x=.62f;b.mat.surfaceParams.y=.08f;}
else if(name=="window_shard"){b.mat.surfaceParams.x=.14f;b.mat.surfaceParams.y=.58f;}
else if(name=="wet_paving"){b.mat.surfaceParams.x=.28f;b.mat.surfaceParams.y=.24f;}
else if(name=="metal"||name=="rust"||name=="pipe_old"){b.mat.surfaceParams.x=.57f;b.mat.surfaceParams.y=.14f;}
else {b.mat.surfaceParams.x=.84f;b.mat.surfaceParams.y=.035f;}
b.mat.detailParams={name=="wardwall"||name=="plaster"||name=="ruin_wall"?1.f:name=="facade_ruin"?-1.f:0.f,name=="lamp"?1.f:0.f,name=="facade_ruin"||name=="ruin_wall"?1.35f:1.f,name=="wet_tile"||name=="wet_paving"||name=="asphalt"?1.f:name=="floor_tile"||name=="medical_tile"||name=="ward_floor"?.55f:0.f};
batches.push_back(std::move(b));}
eage::physics::SimpleWorld world; LoadAsylumCollision(world); eage::physics::CharacterController player(world,{}, {0,2,-65}); eage::physics::FixedStepper stepper; eage::physics::CameraTPP camera; bool freeCam=false, prevF=false, prevJump=false, jumpPending=false; bool vsync=true,showHud=true,flashlight=false,fog=true,prevV=false,prevH=false,prevLight=false,prevFog=false; bool culling=true,prevCull=false; int quality=2; bool shadows=false,prevShadow=false; double sceneTime=0; double fpsTime=0; int frames=0,fps=-1; ShowWindow(w,SW_SHOW);float x=0,y=2,z=-65,yaw=0,pitch=0;auto last=std::chrono::steady_clock::now();MSG msg{};while(msg.message!=WM_QUIT){while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}if(msg.message==WM_QUIT)break;auto now=std::chrono::steady_clock::now();double rawDt=std::chrono::duration<double>(now-last).count();float dt=float((std::min)(0.05,rawDt));last=now;sceneTime+=rawDt;auto key=[](int k){return (GetAsyncKeyState(k)&0x8000)!=0;};bool active=GetForegroundWindow()==w; bool toggle=active&&key(VK_F2); if(toggle&&!prevF){freeCam=!freeCam; if(!freeCam)player.Teleport({0,2,-65});} prevF=toggle;
auto toggleKey=[&](int k,bool& previous,bool& value){bool pressed=active&&key(k);if(pressed&&!previous)value=!value;previous=pressed;};
toggleKey(VK_F4,prevV,vsync);toggleKey(VK_F5,prevH,showHud);toggleKey('F',prevLight,flashlight);toggleKey(VK_F3,prevFog,fog);toggleKey(VK_F10,prevCull,culling);toggleKey(VK_F11,prevShadow,shadows);if(active){if(key(VK_F6))quality=0;if(key(VK_F7))quality=1;if(key(VK_F8))quality=2;if(key(VK_F9))quality=3;}
if(active){yaw+=(key(VK_RIGHT)-key(VK_LEFT))*dt; pitch=std::clamp(pitch+(key(VK_UP)-key(VK_DOWN))*dt,-1.4f,1.4f);}
if(freeCam){if(active){float f=(key('W')-key('S'))*dt*5,r=(key('D')-key('A'))*dt*5;x+=sin(yaw)*f+cos(yaw)*r;z+=cos(yaw)*f-sin(yaw)*r;y+=(key('E')-key('Q'))*dt*5;}}
else {eage::physics::CharacterInput input; if(active){input.moveDirWorld=eage::physics::MakeMoveDir(float(key('D')-key('A')),float(key('W')-key('S')),yaw);input.run=key(VK_SHIFT);input.crouchHeld=key(VK_CONTROL);} bool jump=active&&key(VK_SPACE); jumpPending|=jump&&!prevJump;prevJump=jump;stepper.Advance(dt,[&](float tick){input.jumpPressed=jumpPending;jumpPending=false;world.Step(tick);player.Update(input,tick);}); if(player.State().position.y < -15)player.Teleport({0,2,-65}); auto eyePos=player.EyePosition();x=eyePos.x;y=eyePos.y;z=eyePos.z;}
fpsTime+=rawDt;++frames;if(fpsTime>=0.5){fps=int(std::lround(frames/fpsTime));auto stats=perf.GetStats();std::wstring title=L"EAGE 0.1.9 | FPS: "+std::to_wstring(fps)+L" | CPU submit: "+std::to_wstring(int(stats.cpuFrameMs))+L"ms | GPU: "+(stats.gpuTimingValid?std::to_wstring(int(stats.gpuFrameMs))+L"ms":L"n/a")+L" | Draw: "+std::to_wstring(stats.drawCalls)+L" | Tri: "+std::to_wstring(stats.triangles)+L" | Q: "+std::to_wstring(quality+1)+(culling?L" | Cull ON":L" | Cull OFF")+(shadows?L" | Shadow ON":L" | Shadow OFF");SetWindowTextW(w,title.c_str());fpsTime=0;frames=0;}

perf.BeginFrame(c.Get());FrameConstants fc;auto eye=XMVectorSet(x,y,z,1);auto dir=XMVectorSet(sin(yaw)*cos(pitch),sin(pitch),cos(yaw)*cos(pitch),0);XMStoreFloat4x4(&fc.viewProj,XMMatrixLookToLH(eye,dir,XMVectorSet(0,1,0,0))*XMMatrixPerspectiveFovLH(XM_PIDIV4,1280.f/720,.05f,quality==0?80.f:quality==1?130.f:quality==2?200.f:250.f));fc.cameraPos={x,y,z,flashlight?1.f:0.f};fc.sunDirIntensity={.48f,-.55f,-.65f,.52f};fc.sunColor={.58f,.73f,1,.105f};fc.fogColorStart={.013f,.020f,.030f,quality>=2?17.f:30.f};fc.fogParams={quality==0?85.f:125.f,fog?1.f:0.f,float(quality),float(std::fmod(sceneTime,10000.0))};fc.flashDirection={float(sin(yaw)*cos(pitch)),float(sin(pitch)),float(cos(yaw)*cos(pitch)),22.f};LightConstants lc;const int maxLights=quality==0?0:quality==1?3:quality==2?4:6;
std::array<float,6> nearest;nearest.fill(std::numeric_limits<float>::max()); std::array<int,6> chosen;chosen.fill(-1);
for(size_t i=0;i<std::size(kAsylumLights);++i){const auto& l=kAsylumLights[i];float dx=l.x-x,dy=l.y-y,dz=l.z-z;if(std::floor(l.y/4.f)!=std::floor(y/4.f))continue;float dist=dx*dx+dy*dy+dz*dz; if(dist>1600)continue;for(int j=0;j<maxLights;++j)if(dist<nearest[j]){for(int k=maxLights-1;k>j;--k){nearest[k]=nearest[k-1];chosen[k]=chosen[k-1];}nearest[j]=dist;chosen[j]=int(i);break;}}
int used=0;for(int j=0;j<maxLights&&chosen[j]>=0;++j){const auto& l=kAsylumLights[chosen[j]];float flicker=(chosen[j]%9==0)?float(.72+.28*std::sin(sceneTime*7.0+chosen[j])):1.f;lc.posRadius[j]={l.x,l.y,l.z,l.radius};float level=std::floor(l.y/4.f);
bool outside=std::abs(l.z)>38.f;
float red=outside?1.f:level<0?1.0f:level>=2?.91f:.82f;float green=outside?.72f:level<0?.79f:level>=2?.90f:.96f;float blue=outside?.43f:level<0?.53f:level>=2?.82f:1.0f;
lc.colorPower[j]={red,green,blue,l.power*flicker*2.7f};++used;}
bool shadowActive=shadows&&flashlight&&quality>=2;lc.control={float(used),shadowActive?1.f:0.f,0,0};
ID3D11ShaderResourceView* nullView=nullptr;c->PSSetShaderResources(2,1,&nullView);
if(shadowActive){FrameConstants sf=fc;XMStoreFloat4x4(&sf.viewProj,XMMatrixLookToLH(eye,dir,XMVectorSet(0,1,0,0))*XMMatrixPerspectiveFovLH(1.30f,1.f,.10f,22.f));lc.shadowVP=sf.viewProj;c->UpdateSubresource(frame.Get(),0,nullptr,&sf,0,0);c->OMSetRenderTargets(0,nullptr,shadowDS.Get());c->ClearDepthStencilView(shadowDS.Get(),D3D11_CLEAR_DEPTH,1,0);D3D11_VIEWPORT svp{0,0,float(shadowSize),float(shadowSize),0,1};c->RSSetViewports(1,&svp);c->RSSetState(rs.Get());c->IASetInputLayout(layout.Get());c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(nullptr,nullptr,0);ID3D11Buffer* sfv=frame.Get(),*sob=object.Get();c->VSSetConstantBuffers(0,1,&sfv);c->VSSetConstantBuffers(2,1,&sob);auto spl=eage::assets::ExtractPlanes(sf.viewProj.m);for(auto& b:batches){bool bound=false;for(const auto& sector:b.sectors){if(!eage::assets::Visible(sector,spl))continue;if(!bound){b.mesh.Bind(c.Get());bound=true;}c->DrawIndexed(sector.count,sector.first,0);perf.RecordDraw(sector.count);}}}
c->UpdateSubresource(lightBuffer.Get(),0,nullptr,&lc,0,0);c->UpdateSubresource(frame.Get(),0,nullptr,&fc,0,0);float clear[]={.006f,.009f,.014f,1};c->ClearRenderTargetView(hdrRT.Get(),clear);c->ClearDepthStencilView(ds.Get(),D3D11_CLEAR_DEPTH,1,0);
ID3D11RenderTargetView* target=rt.Get();ID3D11RenderTargetView* sceneTarget=hdrRT.Get();D3D11_VIEWPORT vp{0,0,1280,720,0,1};c->RSSetViewports(1,&vp);c->RSSetState(rs.Get());
// Sky writes no depth; geometry is rendered over it.
c->OMSetRenderTargets(1,&sceneTarget,nullptr);c->IASetInputLayout(nullptr);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
c->VSSetShader(fullVS.Get(),nullptr,0);c->PSSetShader(skyPS.Get(),nullptr,0);ID3D11Buffer* skyFrame=frame.Get();c->PSSetConstantBuffers(0,1,&skyFrame);c->Draw(3,0);perf.RecordDraw(3);
c->OMSetRenderTargets(1,&sceneTarget,ds.Get());c->IASetInputLayout(layout.Get());c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(ps.Get(),nullptr,0);ID3D11Buffer* fb=frame.Get(),*mb=material.Get(),*ob=object.Get();c->VSSetConstantBuffers(0,1,&fb);c->PSSetConstantBuffers(0,1,&fb);c->PSSetConstantBuffers(1,1,&mb);c->VSSetConstantBuffers(2,1,&ob);ID3D11SamplerState* sp=sam.Get();c->PSSetSamplers(0,1,&sp);ID3D11Buffer* lb=lightBuffer.Get();c->PSSetConstantBuffers(3,1,&lb);if(shadowActive){ID3D11ShaderResourceView* sr=shadowSRV.Get();c->PSSetShaderResources(2,1,&sr);ID3D11SamplerState* sc=shadowSampler.Get();c->PSSetSamplers(1,1,&sc);}auto planes=eage::assets::ExtractPlanes(fc.viewProj.m);for(auto& b:batches){
    bool bound=false;unsigned first=0,count=0;auto flush=[&](){if(!count)return;if(!bound){c->UpdateSubresource(material.Get(),0,nullptr,&b.mat,0,0);b.texture.BindPS(c.Get(),0);b.normal.BindPS(c.Get(),1);b.mesh.Bind(c.Get());bound=true;}c->DrawIndexed(count,first,0);perf.RecordDraw(count);count=0;};
    for(const auto& sector:b.sectors){if(culling&&!eage::assets::Visible(sector,planes))continue;unsigned gap=count?sector.first-(first+count):0;if(count&&gap>216)flush();if(!count)first=sector.first;count=sector.first+sector.count-first;}flush();}
// Transition HDR RTV to SRV before drawing the post-process to the back buffer.
c->OMSetRenderTargets(1,&target,nullptr);c->IASetInputLayout(nullptr);c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);c->VSSetShader(fullVS.Get(),nullptr,0);c->PSSetShader(postPS.Get(),nullptr,0);ID3D11ShaderResourceView* hdrView=hdrSRV.Get();c->PSSetShaderResources(0,1,&hdrView);c->Draw(3,0);perf.RecordDraw(3);c->PSSetShaderResources(0,1,&nullView);
if(showHud){c->OMSetRenderTargets(1,&target,nullptr);hud.Draw(c.Get(),fps,vsync);}perf.EndFrame(c.Get(),std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-now).count());check(s->Present(vsync?1:0,0));}if(SUCCEEDED(com))CoUninitialize();return 0;}catch(const std::exception& e){MessageBoxA(nullptr,e.what(),"EAGE error",MB_OK|MB_ICONERROR);if(SUCCEEDED(com))CoUninitialize();return 1;}}
