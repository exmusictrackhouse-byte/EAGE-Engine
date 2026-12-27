#include "mfc/Valley.h"
#include <iostream>
using namespace eage::mfc;
int main(){
 Valley v;
 if(v.motor.Start()||!v.motor.PickUp(PartId::Battery)||!v.motor.MountHeld())return 1;
 v.motor.Tighten(PartId::Battery);
 if(v.motor.Start()||!v.motor.Tighten(PartId::Battery)||!v.motor.Start())return 2;
 for(int i=0;i<600;i++)v.tick(1.f/60,1,0,false);
 if(v.car.z>-100||v.fuel>=12)return 3;
 for(int i=0;i<120;i++)v.tick(1.f/60,0,0,true);
 if(v.speed!=0)return 4;
 v.service(6);v.service(3);v.service(3);
 if(v.cash!=95)return 5;
 v.loose[0]={10,0,-10};
 std::stringstream save;v.save(save);Valley loaded(false);
 if(!loaded.load(save)||loaded.car.z!=v.car.z||loaded.loose[0].x!=10||!loaded.motor.Running())return 6;
 float sum=0;
 for(auto s:roads){
  for(int n=0;n<=100;n++)if(!valid(eage::math::Lerp(s.a,s.b,n*.01f)))return 7;
  if(!s.dirt||s.a.z==0)continue;
  sum+=Length(s.b-s.a);
  if(nearPlace(s.b)>0){std::cout<<sum<<" m\n";if(sum<7000)return 8;sum=0;}
 }
}
