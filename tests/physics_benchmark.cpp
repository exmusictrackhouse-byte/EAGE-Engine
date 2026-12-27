#include "AsylumCollision.h"
#include "physics/SimpleWorld.h"
#include "physics/CharacterController.h"
#include <chrono>
#include <iostream>
using namespace eage::physics;
int main(){SimpleWorld w;LoadAsylumCollision(w);CharacterController player(w,{}, {0,2,-65});CharacterInput in;auto start=std::chrono::steady_clock::now();for(int i=0;i<12000;++i){in.moveDirWorld={0,0,i%600<300?1.f:-1.f};player.Update(in,1.f/60);}std::cout<<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<" ms; final y "<<player.State().position.y<<"\n";}
