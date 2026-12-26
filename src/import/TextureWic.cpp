#include "TextureWic.h"
#include <wincodec.h>
#include <vector>
namespace eage::assets {
bool LoadPng(ID3D11Device* device,const std::filesystem::path& path,graphics::Texture2D& out,bool srgb){
using Microsoft::WRL::ComPtr;
ComPtr<IWICImagingFactory> factory; ComPtr<IWICBitmapDecoder> decoder; ComPtr<IWICBitmapFrameDecode> frame; ComPtr<IWICFormatConverter> converter;
if(FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(factory.GetAddressOf())))||FAILED(factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&decoder))||FAILED(decoder->GetFrame(0,&frame))||FAILED(factory->CreateFormatConverter(&converter))||FAILED(converter->Initialize(frame.Get(),GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom)))return false;
UINT w=0,h=0;if(FAILED(converter->GetSize(&w,&h))||!w||!h||w>8192||h>8192)return false;std::vector<uint8_t> pixels(size_t(w)*h*4);if(FAILED(converter->CopyPixels(nullptr,w*4,static_cast<UINT>(pixels.size()),pixels.data())))return false;return out.CreateFromRGBA8(device,w,h,pixels,srgb);
}}
