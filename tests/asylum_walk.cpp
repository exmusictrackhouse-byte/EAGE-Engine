#include "../src/AsylumCollision.h"
#include "physics/SimpleWorld.h"
#include "physics/CharacterController.h"
#include <iostream>
int main(){using namespace eage::physics;SimpleWorld w;LoadAsylumCollision(w);CharacterController p(w,{}, {0,2,-48});CharacterInput in;for(int i=0;i<120;++i)p.Update(in,1.f/60);if(!p.State().grounded)return 1;in.moveDirWorld={0,0,1};for(int i=0;i<600;++i)p.Update(in,1.f/60);auto s=p.State();std::cout<<w.BodyCount()<<" boxes; feet "<<s.position.x<<","<<s.position.y<<","<<s.position.z<<"\n";return s.position.z>-38 && s.grounded?0:2;}
