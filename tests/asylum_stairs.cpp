#include "../src/AsylumCollision.h"
#include "physics/SimpleWorld.h"
#include "physics/CharacterController.h"
#include <iostream>
#include <cmath>
using namespace eage::physics;
int main(){SimpleWorld w;LoadAsylumCollision(w);CharacterController p(w,{}, {-1.5f,-3.9f,7.f});CharacterInput in;
 auto tick=[&](Vec3 d){in.moveDirWorld=d;p.Update(in,1.f/60);};
 auto go=[&](float x,float z){for(int i=0;i<1000;++i){auto s=p.State().position;float dx=x-s.x,dz=z-s.z,len=std::sqrt(dx*dx+dz*dz);if(len<.04f){for(int j=0;j<20;++j)tick({});return true;}tick({dx/len,0,dz/len});}return false;};
 auto check=[&](float y){auto s=p.State();std::cout<<s.position.x<<","<<s.position.y<<","<<s.position.z<<" expected "<<y<<" grounded "<<s.grounded<<"\n";return std::abs(s.position.y-y)<.12f&&s.grounded;};
 for(int j=0;j<60;++j){tick({});}
 if(!check(-4))return 1;
 for(int l=-1;l<3;++l){if(!go(-1.5f,15.5f)||!check(float(l*4+2))||!go(1.5f,15.5f)||!go(1.5f,7.f)||!check(float((l+1)*4)))return 2;if(l<2&&!go(-1.5f,7.f))return 3;}
 for(int l=2;l>=-1;--l){if(!go(1.5f,15.5f)||!check(float(l*4+2))||!go(-1.5f,15.5f)||!go(-1.5f,7.f)||!check(float(l*4)))return 4;if(l>-1&&!go(1.5f,7.f))return 5;}
 return 0;
}
