#pragma once
#include "world.h"
struct Drop{V4 p,c;};
vector<Drop> drops;
struct Palette{V dark,ink,lit,tip;};
Palette pal(int a,int b,int c,int d){return {rgb(a),rgb(b),rgb(c),rgb(d)};}
vector<Palette> pigment={
 pal(0x021238,0x034485,0x03D4D3,0x93FFEA),pal(0x0A1649,0x154AC0,0x3BA3FF,0xC8F8FF),
 pal(0x21062D,0xA01150,0xFF4637,0xFFBF57),pal(0x2A052D,0x982485,0xFF598E,0xFFE5BA),
 pal(0x10103C,0x4026AA,0xB378FF,0xFFACDD),pal(0x11405B,0x2185B2,0x79E6DF,0xFFF5D8),
 pal(0x361636,0xCE3B22,0xFFA10C,0xFFF1A1),pal(0x042248,0x00747F,0x18DFBD,0xE0FF99)};
V shade(const Palette &p,float v){
 float a=sat(2.7f*v),b=sat((v-.37f)*2.8f),c=sat((v-.73f)*3.68f);
 return mixv(mixv(mixv(p.dark,p.ink,a),p.lit,b),p.tip,c);
}
float openAir(float z){return ss(82,102,z)*ss(158,137,z)+ss(170,199,z);}
float aperture(float z){return 1.f+.25f*cosf(z*.14f)+.49f*openAir(z);}
vector<V4> generateGuide(){
 vector<V4> v;
 for(int i=0;i<1536;i++){
  float z=i*.25f-30;V p=center(z);
  v.push_back(V4{p.x,p.y,aperture(z),openAir(z)});
 }
 return v;
}
void makeDrops(float countScale){
 Rng rng{7823649};
 auto rf=[&](){return rng.r();};auto g=[&](){return rng.g();};
 auto add=[&](V p,V c,float r,float a){
  if(p.z< -6||p.z>323)return;
  V d=p-center(p.z);
  float h=sqrtf(d.x*d.x+d.y*d.y);
  if(r>0&&h<1.7f)return;
  drops.push_back({ext(p,r),ext(c,a*(r>0?ss(1.7,3.65,h):1.f))});
 };
 drops.reserve(18400000*countScale);
 struct Swell{float z,az,extent,rad,spin,lift;int col;};
 vector<Swell> anchors={
 {15,2.75,38,7,-1.75,0,0},{26,-.68,36,7,1.8,0,5},{34,2.1,36,8.0,-2.6,-2,7},{44,-1.28,36,7,1.9,-1,4},
 {53,.55,40,7.5,-2.6,-1,2},{65,2.1,32,7,-2.1,1,3},{79,-.2,33,8.2,-2.4,0,2},{87,3.3,29,7,1.95,-2,4},
 {98,1.27,40,9,-3.6,0,6},{110,-.97,42,8,2.6,-1,7},{127,2.8,36,8,-2.1,-1,3},
 {139,-.58,32,6.8,2.4,0,1},{152,2.06,29,7,2.2,-1,4},{166,.23,34,6,2.8,0,3},
 {171,3.87,40,7,3.5,.3,2},{186,2.46,33,7,2.4,-1,6},{198,-.4,42,9,-1.9,-1,5},
 {211,3.12,38,8,2.5,0,2},{232,-.85,51,10,-1.8,-1,3},{251,3.6,48,9,-1.9,-2,6}};
 // pigment currents follow the canyon, each forming folded and rolling edges
 int idx=-1;
 for(int k=0;k<94;k++){
  bool hero=k<anchors.size();
  Swell w=hero?anchors[k]:Swell{rf()*296.f,rf()*2*inkPi,19.f+rf()*37,9.f+rf()*13,rng.u()*3,-1,0};
  if(!hero){int cols[]={0,1,7,5,0,1,4,2,3,4,5};w.col=cols[int(rf()*11)];if((w.z>35&&w.z<103||w.z>136&&w.z<204)&&rf()>.48)w.col=(rf()<.48?2:3);}
  auto &pal=pigment[w.col];
  float phase=rf()*2*inkPi;int sign=rng.u()<0?-1:1;
  float width=hero?3.25f:5.8f;float swell=hero?2.2f:4.3f;
  int n=int((hero?297000:62000)*countScale);
  for(int i=0;i<n;i++){
   float u=rng.u(),v=rf();float veil=1-u*u;
   float z=w.z+u*w.extent*.50f;
   float a=w.az+u*w.spin*.64f+.33f*sinf(u*3.5f+phase)+.14f*cosf(u*6.f);
   float curl=sign*(v*6.85f-2.8f+1.35f*sinf(3*u+phase)+.55f*cosf(u*6));
   float dist=width*(1.42f-v)*(.35f+.65f*veil);
   float scatter=.013f+.13f*rf()*rf()+.026f*v;
   if(i%9==0)scatter*=4.85f;
   float R=w.rad+swell*.69f*sinf(5.6f*u+phase)+dist*cosf(curl)+g()*scatter;
   float S=dist*sinf(curl)+g()*scatter;
   R+=.23f*sinf(v*23+u*7+phase);
   float qz=z+g()*scatter*.55f+.37f*S*sinf(3*u+phase);
   V C=center(qz);
   V p=C+V{R*cosf(a)-S*sinf(a),R*sinf(a)+S*cosf(a)+w.lift,0};
   float density=.33f+.295f*sinf(u*4.5f+phase+v*8)+.17f*sinf(v*19+phase*5)+.090f*cosf(v*55+u*9)+.055f*sinf(v*170+u*12)+.045f*g();
   float brightness=1+1.4f*powf(rf(),6);
   if(!hero)brightness*=.41f;
   V col=shade(pal,density)*brightness;
   int kind=i%21;
   float r=0,alpha=0;
   if(kind<2){r=.065f+.185f*rf();alpha=.12f+.29f*rf();}
   else if(kind<6){r=.042f+.064f*rf();alpha=.25f+.39f*rf();}
   else{r=.009f+.028f*rf()*rf();alpha=.44f+.52f*rf();}
   if(kind==10&&rf()<.18f&&density>.53f){col=pal.tip*(1+3*rf());alpha=.87f;}
   float air=openAir(p.z)*ss(-2.5f,2.7f,p.y-C.y);
   float space=(1.f-.998f*air)*(hero?1.f:.48f)*ss(2.65,5.2,R);
   add(p,col,r*(hero?1.f:1.4f),alpha*ss(1,.77,fabsf(u))*space);
  }
 }
 // Dense fine grains accumulate on thin, curling edges of pigment.
 for(int i=0;i<anchors.size();i++){
  auto w=anchors[i];auto pal=pigment[w.col];float phase=rf()*6.28f;
  for(int k=0;k<10;k++){
   float a0=phase+k*.73f;float f=k*.1f;
   for(int j=0;j<12400*countScale;j++){
    float u=rng.u(),v=rf(),p0=1-u*u;
    float az=w.az+.34f+w.spin*u*.70f+.26f*sinf(4*u+phase)+f*.47f+.033f*v;
    float z=w.z+u*w.extent*.45f+2.0f*f;
    float curl=3.7f*u+phase+f*2.5f+.31f*v;
    float R=w.rad-1.85f+2.35f*sinf(5*u+phase)+1.55f*cosf(curl)+f*.21f+v*.17f;
    float S=2.46f*sinf(curl)+.66f*sinf(u*8.6f+f*6);
    float drift=.008f+.031f*v*v+.16f*powf(rf(),9.f);
    R+=drift*g();S+=drift*g();
    float dx=R*cosf(az)-S*sinf(az),dy=R*sinf(az)+S*cosf(az)+w.lift;
    V p=center(z)+V{dx,dy,g()*drift};
    V color=mixv(pal.ink,pal.lit,.45f+.41f*sinf(8*u+a0)+.13f*v);
    if(j%11==0||k==1)color=mixv(pal.tip,pal.lit,v)*(.8f+1.2f*rf());
    if(j%29==0)color=pal.tip*(2.f+2.5f*rf());
    float al=ss(.0f,.43f,p0)*(.44f+.53f*rf())*(1.f-openAir(z)*ss(-1,2.f,dy))*ss(2.7f,4.f,R);
    add(p,color,.005f+.013f*rf(),al);
   }
  }
 }
 // Fine metallic inks in the surface: groups of parallel hairlines and scattered grains.
 for(int j=0;j<80;j++){
  float z0=j*3.19f+rf()*5,ang=rf()*6.283f,spin=rng.u()*1.8f,R=4+rf()*7;
  int n=int(5600*countScale);
  auto &pal=pigment[(j%3==0?0:6)];
  for(int i=0;i<n;i++){
   float u=rng.u(),v=i%8*.044f+.006f*g();
   float z=z0+u*12.4f+v;
   float a=ang+spin*u+v*.58f+.10f*sinf(8*u+v*6);
   float radius=R+1.4f*sinf(5*u+v)+v*2+.022f*g();
   V p=center(z)+V{radius*cosf(a),radius*sinf(a),0};
   add(p,(pal.tip+V{.15f,.13f,.08f})*(.75f+rf()*2),.006f+.014f*rf(),rf()*.69f*(1-u*u)*(1-openAir(z)*ss(-1,3,sinf(a)*radius)));
  }
 }
 for(int i=0;i<int(82000*countScale);i++){
  float z=rf()*280, a=rf()*6.283f, R=1+rf()*17;
  V p=center(z)+V{R*cosf(a),R*sinf(a),0};
  float r=.006f+.021f*powf(rf(),3.f);
  if(i%10==0)add(p,V{1.6f,2,2.3f},-(.012f+.048f*powf(rf(),4)),.20f+rf()*.37f);
  else add(p,(rf()>.40f?V{1.7f,1.16f,.54f}:V{.65f,1.45f,1.7f})*(.45f+rf()*1.6f),r,.22f+rf()*.51f);
 }
}
