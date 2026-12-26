#pragma once
#include <array>
#include <filesystem>
#include <vector>
#include <string>
#include <map>
namespace eage::assets {
struct Vertex { std::array<float,3> p,n; std::array<float,2> uv; };
struct Material { std::array<float,3> color{1,1,1}; float opacity=1, shininess=20, specular=0; std::filesystem::path texture; };
struct Part { std::vector<Vertex> vertices; std::vector<unsigned> indices; };
struct Model { std::map<std::string,Material> materials; std::map<std::string,Part> parts; };
Model LoadObj(const std::filesystem::path& path);
}
