#include "../src/import/ObjImport.h"
#include <iostream>
int main(int argc,char** argv){try{for(int i=1;i<argc;++i){auto m=eage::assets::LoadObj(argv[i]);size_t v=0,t=0;for(auto& [name,p]:m.parts){v+=p.vertices.size();t+=p.indices.size()/3;for(auto x:p.indices)if(x>=p.vertices.size())return 2;}std::cout<<argv[i]<<": "<<v<<" vertices, "<<t<<" triangles, "<<m.parts.size()<<" batches\n";}return 0;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
