#pragma once
#include "EngineAssembly.h"
#include "GarageScene.h"
#include <cmath>
#include <sstream>
#include <iomanip>
namespace eage::mfc {
using math::Length;
using math::Dot;
inline Vec3 forward(float a){return {std::sin(a),0,std::cos(a)};}
inline Vec3 rightOf(float a){return {std::cos(a),0,-std::sin(a)};}
struct Place{const char* name; Vec3 p;};
inline const Place places[]={
 {"DOM",{0,0,-20}},{"SKLEP",{6300,0,-6100}},{"STACJA",{5700,0,-4400}},
 {"MECHANIK",{3100,0,-4000}},{"ZLOM",{-1050,0,-5650}},{"TARTAK",{3300,0,-8380}},
 {"ZAKLAD",{7450,0,-3100}},{"CMENTARZ",{150,0,-7750}}};
struct Segment{Vec3 a,b;bool dirt;};
inline const auto roads=[]{
 std::vector<Segment> all;
 auto link=[&](int i,int j,bool dirt,std::initializer_list<Vec3> path){
  auto p=places[i].p;
  for(auto q:path){all.push_back({p,q,dirt});p=q;}
  all.push_back({p,places[j].p,dirt});
 };
 all.push_back({{0,0,0},places[0].p,true});
 link(0,4,true,{{-870,0,-430},{-1620,0,-1200},{-440,0,-2000},{-1710,0,-2850},{-660,0,-3800},{-1610,0,-4780}});
 link(0,3,true,{{0,0,-680},{970,0,-1160},{360,0,-1930},{1850,0,-2380},{1120,0,-3100},{2200,0,-3700},{2650,0,-2820}});
 link(0,2,true,{{1500,0,-190},{2250,0,-1300},{3220,0,-900},{4600,0,-1800},{4040,0,-2650},{5340,0,-3200}});
 link(4,7,false,{{-1230,0,-6600},{-680,0,-7100}});
 link(7,5,false,{{1500,0,-8290},{2210,0,-8000}});
 link(5,1,false,{{4810,0,-8070},{6000,0,-7250}});
 link(1,2,false,{{6110,0,-5190}});
 link(2,3,false,{{4700,0,-4210},{4150,0,-3900}});
 link(3,4,false,{{1450,0,-4240},{420,0,-4100},{-800,0,-4830}});
 link(2,6,false,{{6720,0,-3870}});
 return all;
}();
inline float distanceTo(Vec3 p,Segment s){
 auto v=s.b-s.a; p.y=0;
 return Length(p-s.a-v*std::clamp(Dot(p-s.a,v)/Dot(v,v),0.f,1.f));
}
inline bool lake(Vec3 p){
 float x=(p.x-2700)/2800,z=(p.z+6100)/1500;
 return x*x+z*z<1;
}
inline bool valid(Vec3 p){
 return p.x>=-2000&&p.x<=8000&&p.z>=-9000&&p.z<=1000&&std::isfinite(p.y)&&!lake(p);
}
inline int nearPlace(Vec3 p,float radius=20){
 p.y=0;
 for(int i=0;i<8;i++)if(Length(p-places[i].p)<radius)return i;
 return -1;
}
struct Valley{
 EngineAssembly motor;
 Vec3 car{0,0,-4},feet{8,0,-4};
 float yaw=math::kPi,speed=0,fuel=12,hunger=15,thirst=20,tired=12,minutes=480;
 int cash=55,food=2;
 bool parcel=false;
 std::array<Vec3,PartCount> loose{};
 explicit Valley(bool quick=true){
  for(unsigned i=0;i<PartCount;i++){
   loose[i]=GaragePartSlots()[i];
   if(quick&&i<23){
    auto id=PartId(i);
    motor.PickUp(id);motor.MountHeld();
    for(unsigned b=0;b<GetPartDefinition(id).requiredBolts;b++)motor.Tighten(id);
   }
  }
  loose[23]={2.6f,.63f,-5};
  if(quick)motor.SetFluids({true,true,true});
 }
 Vec3 local(float x,float z)const{return car+forward(yaw)*z+rightOf(yaw)*x;}
 void tick(float dt,float gas,float steer,bool brake){
  minutes+=dt*.15f;
  hunger=std::min(100.f,hunger+dt*.026f);
  thirst=std::min(100.f,thirst+dt*.041f);
  tired=std::min(100.f,tired+dt*.020f);
  motor.Update(dt,std::abs(gas));
  if(!motor.Running()){speed=0;return;}
  float limit=3;
  for(auto s:roads)if(distanceTo(car,s)<(s.dirt?4:5))limit=std::max(limit,s.dirt?16.f:24.f);
  float target=brake?0:gas*(gas<0?4:limit);
  float change=dt*(brake?10:std::abs(speed)>limit?8:gas==0?1.6f:3.6f);
  speed+=std::clamp(target-speed,-change,change);
  yaw=std::remainder(yaw+dt*steer*std::clamp(speed*.21f,-1.15f,1.15f),2*math::kPi);
  auto p=car+forward(yaw)*(dt*speed);
  if(valid(p)&&!(p.x>-7.8f&&p.x<14&&p.z>-1.9f&&p.z<14)&&!(p.x>4&&p.x<14&&p.z>-10&&p.z<0))car=p;
  else speed=0;
  fuel=std::max(0.f,fuel-dt*(.0002f+.0001f*std::abs(speed)));
  if(fuel==0){motor.Stop();speed=0;auto f=motor.Fluids();f.diesel=false;motor.SetFluids(f);}
 }
 std::string service(int place){
  if(place==1&&cash>=4){cash-=4;food+=2;return "Chleb x2  -4 CHF";}
  if(place==2&&cash>=10&&fuel<=30&&!motor.Running()){
   cash-=10;fuel+=10;auto f=motor.Fluids();f.diesel=true;motor.SetFluids(f);return "Diesel +10 L";}
  if(place==6&&!parcel){parcel=true;return "Zawiez paczke do mechanika";}
  if(place==3&&parcel){parcel=false;cash+=40;return "Dostawa +40 CHF";}
  return "Brak transakcji";
 }
 bool save(std::ostream& out)const{
  out<<std::setprecision(9)<<"VALLEY1 "<<car.x<<' '<<car.z<<' '<<yaw<<' '<<feet.x<<' '<<feet.z<<' '
     <<fuel<<' '<<hunger<<' '<<thirst<<' '<<tired<<' '<<minutes<<' '<<cash<<' '<<food<<' '<<parcel<<'\n';
  for(auto p:loose)out<<p.x<<' '<<p.y<<' '<<p.z<<'\n';
  return motor.Save(out).ok;
 }
 bool load(std::istream& in){
  Valley v(false);std::string tag;
  if(!(in>>tag>>v.car.x>>v.car.z>>v.yaw>>v.feet.x>>v.feet.z>>v.fuel>>v.hunger>>v.thirst>>v.tired>>v.minutes>>v.cash>>v.food>>v.parcel)
   ||tag!="VALLEY1"||!valid(v.car)||!valid(v.feet)||v.fuel<0||v.fuel>40||v.cash<0||v.food<0||v.minutes<0)return false;
  for(float n:{v.hunger,v.thirst,v.tired})if(!(n>=0&&n<=100))return false;
  for(auto& p:v.loose)if(!(in>>p.x>>p.y>>p.z)||!valid(p)||p.y<0||p.y>6)return false;
  if(!v.motor.Load(in))return false;
  *this=v;return true;
 }
};
}
