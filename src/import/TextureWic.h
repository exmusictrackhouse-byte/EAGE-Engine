#pragma once
#include "../graphics/Texture2D.h"
#include <filesystem>
namespace eage::assets { bool LoadPng(ID3D11Device*, const std::filesystem::path&, graphics::Texture2D&, bool srgb=true); }
