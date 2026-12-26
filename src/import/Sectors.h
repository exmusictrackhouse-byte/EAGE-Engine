#pragma once
#include "ObjImport.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>
#include <stdexcept>
namespace eage::assets {
struct Sector { unsigned first=0,count=0; std::array<float,3> lo{},hi{}; };
inline std::vector<Sector> BuildSectors(Part& p) {
    struct Group { Sector b; std::vector<unsigned> idx; };
    std::map<std::tuple<int,int,int>,Group> groups;
    if(p.indices.size()%3) throw std::runtime_error("Non-triangle mesh");
    for(size_t i=0;i<p.indices.size();i+=3){
        std::array<float,3> c{};
        for(int j=0;j<3;++j) for(int a=0;a<3;++a)c[a]+=p.vertices.at(p.indices[i+j]).p[a]/3.f;
        auto& g=groups[{int(std::floor(c[0]/32)),int(std::floor(c[2]/32)),int(std::floor(c[1]/8))}];
        if(g.idx.empty()){g.b.lo.fill(std::numeric_limits<float>::max());g.b.hi.fill(-std::numeric_limits<float>::max());}
        for(int j=0;j<3;++j){auto id=p.indices[i+j];g.idx.push_back(id);for(int a=0;a<3;++a){float v=p.vertices[id].p[a];g.b.lo[a]=std::min(g.b.lo[a],v);g.b.hi[a]=std::max(g.b.hi[a],v);}}
    }
    p.indices.clear();std::vector<Sector> result;
    for(auto& [key,g]:groups){g.b.first=static_cast<unsigned>(p.indices.size());g.b.count=static_cast<unsigned>(g.idx.size());p.indices.insert(p.indices.end(),g.idx.begin(),g.idx.end());result.push_back(g.b);}
    return result;
}
using Planes=std::array<std::array<float,4>,6>;
// Row-vector Direct3D clip space, z in [0,w].
inline Planes ExtractPlanes(const float (&m)[4][4]) {
    Planes p{};for(int a=0;a<4;++a){p[0][a]=m[a][3]+m[a][0];p[1][a]=m[a][3]-m[a][0];p[2][a]=m[a][3]+m[a][1];p[3][a]=m[a][3]-m[a][1];p[4][a]=m[a][2];p[5][a]=m[a][3]-m[a][2];}return p;
}
inline bool Visible(const Sector& s,const Planes& p){
    for(const auto& plane:p){float d=plane[3];for(int a=0;a<3;++a)d+=plane[a]*(plane[a]>=0?s.hi[a]:s.lo[a]);if(d< -0.001f)return false;}return true;
}
}
