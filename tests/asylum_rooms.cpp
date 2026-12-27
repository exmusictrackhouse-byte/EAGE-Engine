#include "../src/AsylumCollision.h"
#include "../src/AsylumRooms.h"
#include "physics/SimpleWorld.h"
#include "physics/CharacterController.h"
#include <iostream>
#include <cmath>
using namespace eage::physics;
int main(){SimpleWorld w;LoadAsylumCollision(w);int passed=0;for(const auto& r:kAsylumRooms){CharacterController p(w,{}, {r.x,r.y+.03f,r.approach});CharacterInput in;in.moveDirWorld={0,0,r.inside>r.approach?1.f:-1.f};for(int i=0;i<60;++i)p.Update({},1.f/60);for(int i=0;i<110;++i)p.Update(in,1.f/60);auto s=p.State();if(std::abs(s.position.y-r.y)>.15f||std::abs(s.position.z-r.inside)>.65f||!s.grounded){std::cerr<<"blocked room "<<passed<<" at "<<r.x<<","<<r.y<<","<<r.door<<" result "<<s.position.z<<","<<s.position.y<<"\n";return 1;}++passed;}std::cout<<passed<<" room entrances tested\n";}
