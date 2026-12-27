#include "../src/AsylumCollision.h"
#include "physics/SimpleWorld.h"
#include "physics/CharacterController.h"
#include <iostream>
#include <cmath>
using namespace eage::physics;
int main(){SimpleWorld w;LoadAsylumCollision(w);int segments=0;for(int l=-1;l<=3;++l){float y=float(l*4);CharacterController p(w,{}, {0,y+.03f,-20});for(int i=0;i<60;++i)p.Update({},1.f/60);auto go=[&](float x,float z){CharacterInput in;in.run=true;for(int i=0;i<3000;++i){auto s=p.State();float dx=x-s.position.x,dz=z-s.position.z,d=std::sqrt(dx*dx+dz*dz);if(d<.09f){for(int j=0;j<20;++j)p.Update({},1.f/60);++segments;return std::abs(p.State().position.y-y)<.15f&&p.State().grounded;}in.moveDirWorld={dx/d,0,dz/d};p.Update(in,1.f/60);}std::cerr<<"blocked on level "<<l<<" toward "<<x<<","<<z<<" at "<<p.State().position.x<<","<<p.State().position.z<<"\n";return false;};
// Cross-corridors at z=-20,0,20; side connectors x=-42,+42 avoid central stair shaft.
for(auto q:{Vec3{-75,y,-20},Vec3{-42,y,-20},Vec3{-42,y,20},Vec3{-75,y,20},Vec3{75,y,20},Vec3{42,y,20},Vec3{42,y,0},Vec3{-75,y,0},Vec3{75,y,0},Vec3{42,y,0},Vec3{42,y,-20},Vec3{75,y,-20},Vec3{0,y,-20}})if(!go(q.x,q.z))return 1;
}std::cout<<segments<<" corridor segments crossed\n";}
