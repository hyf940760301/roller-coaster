#pragma once
#include "route.h"
struct Vert{V4 p,n,c;};
static vector<Vert> geometry,fish;
static V Kp,Kx,Ky,Kz;
static float Kscale;
static inline V kpmap(V v){return Kx*v.x+Ky*v.y+Kz*v.z;}
void Ktri(V p0,V p1,V p2,V n0,V n1,V n2,V c0,V c1,V c2,float opacity=1.f,float gloss=.15f,float emission=.10f){
 auto add=[&](V p,V n,V c){fish.push_back({ext(Kp+Kscale*kpmap(p),emission),ext(kpmap(n),gloss),ext(c,opacity)});};
 add(p0,n0,c0);add(p1,n1,c1);add(p2,n2,c2);
}
#if __has_include("koi.h")
#include "koi.h"
#else
void koi(float,int,int){}
#endif
struct Rng{
 uint32_t a;
 float r(){a^=a<<13;a^=a>>17;a^=a<<5;return (a&0xffffff)/16777216.f;}
 float u(){return 2*r()-1;}
 float g(){return (u()+u()+u()+u())*.86f;}
};
void setKoi(V p,V front,V up,float scale,float time,int quality,int variant){
 Kp=p;Kx=norm(front);Kz=norm(crossv(Kx,up));Ky=crossv(Kz,Kx);Kscale=scale;
 koi(time,quality,variant);
}
void makeFish(float t){
 fish.clear();
 V up={0,1,0};
 float zcam=zt(t);t=rideTime(t);
 auto hero=[&](float t0,float d,float right,float height,float strafe,float rise,float forwards,float size,int variant){
  float dt=t-t0;
  if(fabsf(dt)>4.5f)return;
  float aim=t0;for(int k=0;k<6;k++)aim+=t0-rideTime(aim);
  View c=camera(aim,1920,960,0,0);
  V f=c.f.xyz,r=c.r.xyz,u=c.u.xyz; V bend=norm(f+.22f*up);
  V p=c.pos.xyz+f*d+r*right+u*height;
  V speed=r*strafe+u*rise+f*forwards;
  p+=speed*dt+up*(.27f*sinf(dt*2.15f)) +bend*(.55f*dt*dt);
  V dir=speed+up*.59f*cosf(dt*2.15f)+bend*(1.1f*dt);
  if(p.z<zcam-size)return;
  setKoi(p,dir,up+.26f*cosf(dt*2.8f)*f,size,t*3.4f+t0,2,variant);
 };
 hero(1.03f,12.5f,-.7f,2.65f,5.2f,1.25f,2,6.9f,0);
 hero(1.18f,12.1f,-4.8f,1.4f,4.2f,.85f,1.7f,2.35f,1);
 hero(4.05f,11,1.3f,5.15f,-6.6f,.95f,.4f,6.3f,1);
 hero(10.65f,10.7f,-2.4f,4.3f,6.1f,1.6f,1.4f,5.7f,1);
 Rng rng{37621};
 for(int g=0;g<22;g++){
  float z=10+g*11.97f;
  int sign=(g%3==0)?1:-1;
  V C=center(z)+V{sign*(4+6*rng.r()),3.f+4.1f*rng.u(),0};
  int cnt=34+int(57*rng.r());
  for(int i=0;i<cnt;i++){
   float offset=rng.g()*4.6f,tt=fromZ(z,timeZ)-.58,t0=t-tt;
   V p=C+V{offset,1.28f*rng.g()+offset*offset*.054f,2.7f*rng.g()};
   float va=1.95f+rng.r()*1.6f;
   V dv=V{-sign*va,.35f*rng.u()-sign*offset*.25f,-.85f+rng.u()*.72f};
   p+=dv*t0;
   float ph=t*6.4f+8*rng.r();p.y+=.18f*sinf(ph*.54f);
   float scale=.24f+.85f*powf(rng.r(),3);
   if(p.z<zcam-3||p.z>zcam+54)continue;
   scale*=ss(3.46f,4.28f,len(p-center(p.z)))*ss(54,42,p.z-zcam);
   if(z>223.f)scale*=ss(-3.4f,-2.f,p.y)*ss(15.8f,13.f,t);
   if(scale<.01f)continue;
   setKoi(p,dv,up,scale,ph,scale>.62f?1:0,g%5==2?2:g%2);
  }
 }
}
Vert vertex(V p,V n,V c,float gl,float em=0){return {ext(p,em),ext(n,gl+5.f),ext(c,1)};}
void quad(Vert a,Vert b,Vert c,Vert d){geometry.push_back(a);geometry.push_back(b);geometry.push_back(c);geometry.push_back(a);geometry.push_back(c);geometry.push_back(d);}
template<class Func>void tube(Func fn,float start,float end,int n,int ring,float w,float h,V c,float gl,float em=0){
 Vert prev[32],cur[32];
 for(int i=0;i<=n;i++){
  float s=start+(end-start)*i/n;Frame a=fn(s);
  for(int j=0;j<ring;j++){
   float ang=j*2*inkPi/ring,cs=cosf(ang),sn=sinf(ang);
   V normal=norm(a.r*cs*h+a.u*sn*w);
   cur[j]=vertex(a.p+a.r*(cs*w)+a.u*(sn*h),normal,c,gl,em);
  }
  if(i)for(int j=0;j<ring;j++){int k=(j+1)%ring;quad(prev[j],prev[k],cur[k],cur[j]);}
  copy(cur,cur+ring,prev);
 }
}
Frame rail(float s){
 float z=zl(s); Frame a=frame(z);
 a.p-=a.u*1.17f;
 return a;
}
void buildTrack(){
 geometry.reserve(2100000);
 V gold=rgb(0xCA7833),lemon=rgb(0xFFCF74),ink=rgb(0x14334B),red=rgb(0xA72719),black=rgb(0x16263C),orange=rgb(0xEF4525);
 float end=lenZ[S-1];
 for(int sign:{-1,1}){
  auto bar=[&](float x,float y,float w,float h,V c,float spec,float emission,int res){
    tube([&](float s){Frame a=rail(s);a.p+=a.r*(x*sign)+a.u*y;return a;},-6,end,1450,res,w,h,c,spec,emission);
  };
  for(float phase:{0.f,3.14159265f}){
    tube([&](float s){Frame a=rail(s);a.p+=a.r*(sign*(.097f+.034f*sinf(s*5.984f+phase)))-a.u*(.333f+.024f*sinf(s*5.984f+phase));return a;},-6,end,3700,5,.008f,.01f,gold,.74f,.2f);
  }
  bar(.755f,-.03f,.083f,.106f,red,.6f,.1f,12);
  bar(.755f,.055f,.073f,.052f,gold,.94f,.12f,12);
  bar(.755f,.106f,.026f,.009f,lemon,.86f,.52f,6);
  bar(.669f,-.029f,.013f,.016f,lemon,.82f,1.45f,6);
  bar(.837f,-.124f,.036f,.045f,ink,.62f,.05f,8);
  bar(.86f,-.143f,.012f,.014f,gold,.8f,.64f,6);
  bar(.19f,-.456f,.021f,.027f,gold,.84f,.22f,8);
 }
 tube([&](float s){auto a=rail(s);a.p-=a.u*.46f;return a;},-6,end,1400,12,.186,.144,black,.22f);
 tube([&](float s){auto a=rail(s);a.p-=a.u*.311f;return a;},-6,end,1400,6,.022,.014,red,.74f,.16f);
 for(int i=0;i<end/1.05f;i++){
  auto a=rail(i*1.05f);
  auto across=[&](float x,float high){
    float y=-.35f+.24f*x*x+high; V normal=norm(a.u-a.r*.48f*x);
    return Frame{a.p+a.r*x+a.u*y,a.f,normal,a.r};
  };
  tube([&](float x){return across(x,0);},-1.006f,1.006f,14,8,.103f,.083f,i%5==0?red:ink,.51f);
  tube([&](float x){return across(x,.08f);},-.98f,.98f,11,5,.027f,.015f,gold,.76f,.14f);
  for(int sg:{-1,1}){
   auto stud=[&](float y){return Frame{a.p+a.r*(.958f*sg)+a.u*(y-.121f),a.r,a.f,a.u};};
   tube(stud,-.071f,.054f,1,8,.088f,.105f,gold,.75f);
   float m=i%5==0?.084f:.042f;
   tube(stud,.05f,.05f+m*1.35f,1,8,m,m,orange,.7f,i%5==0?1.5f:.26f);
   if(i%5==0){
    tube([&](float v){return Frame{a.p+a.r*(sg*(.94f+.29f*sinf(2.9f*v)))+a.u*(-.09f-.53f*v),a.f,a.u,a.r};},0.f,1.f,9,6,.033f,.028f,gold,.81f,.2f);
   }
  }
 }
}
