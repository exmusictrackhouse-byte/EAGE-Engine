#include "../src/import/Sectors.h"
#include <iostream>
#include <map>
using namespace eage::assets;
int main(int argc,char** argv){
 if(argc!=2)return 1;auto model=LoadObj(argv[1]);size_t tris=0,sectors=0,visible=0,submitted=0,draws=0;
 // Perspective looking along +Z from (0,2,-65), 45 degree vertical FOV.
 float sy=1.f/std::tan(3.14159265f/8),sx=sy/(1280.f/720),q=200.f/(200.f-.05f);
 float matrix[4][4]={{sx,0,0,0},{0,sy,0,0},{0,0,q,1},{0,-2*sy,65*q-.05f*q,65}};
 auto planes=ExtractPlanes(matrix);
 for(auto& [name,p]:model.parts){std::map<std::array<unsigned,3>,int> counts;for(size_t i=0;i<p.indices.size();i+=3)++counts[{p.indices[i],p.indices[i+1],p.indices[i+2]}];auto groups=BuildSectors(p);unsigned offset=0,first=0,count=0;
 for(auto& g:groups){if(g.first!=offset||g.count%3)return 2;offset+=g.count;++sectors;if(Visible(g,planes)){visible+=g.count/3;if(count&&g.first-(first+count)>216){submitted+=count/3;++draws;count=0;}if(!count)first=g.first;count=g.first+g.count-first;}for(unsigned i=g.first;i<g.first+g.count;++i){auto& v=p.vertices.at(p.indices.at(i));for(int a=0;a<3;++a)if(v.p[a]<g.lo[a]||v.p[a]>g.hi[a])return 3;}}
 if(count){submitted+=count/3;++draws;}if(offset!=p.indices.size())return 4;for(size_t i=0;i<p.indices.size();i+=3)--counts[{p.indices[i],p.indices[i+1],p.indices[i+2]}];for(auto& [k,c]:counts)if(c)return 5;tris+=p.indices.size()/3;}
 float identity[4][4]={{1,0,0,0},{0,1,0,0},{0,0,1,0},{0,0,0,1}};auto p=ExtractPlanes(identity);
 if(!Visible({0,0,{-0.5f,-0.5f,0.2f},{0.5f,0.5f,0.8f}},p)||Visible({0,0,{2,0,0},{3,1,1}},p)||Visible({0,0,{0,0,-2},{1,1,-1}},p))return 6;
 std::cout<<tris<<" triangles; "<<sectors<<" sectors; "<<visible<<" visible triangles; "<<submitted<<" submitted after range merging; "<<draws<<" draw calls from spawn\n";return 0;
}
