#pragma once
#include "plumes.h"
#include "whale.h"
#include "manta.h"
#include "splash.h"
struct Placement {V c,x,y,z;float span,blend;};
static Placement place;
static vector<Drop> creature,sorted;
static float safety=1.e6f, clearance=1.e6f;
static bool probeGiants=false;
void creaturePoint(V p,V c,float r,float a){
 V pos=place.c+(place.x*p.x+place.y*p.y+place.z*p.z)*place.span;
 if(splash::capture){splash::record(pos,a*place.blend);return;}
 if(place.span>34.f){
    if(pos.y< -4.1f||a<.012f)return;
    a*=ss(-4.1f,-3.67f,pos.y);
    if(p.x<-.45f)a*=ss(-.98f,-.48f,p.x);
    if(a*place.blend<.005f)return;
 }
 if(probeGiants){
  V q=pos-center(pos.z);
  float sep=sqrtf(q.x*q.x+q.y*q.y)-1.65f*r*place.span;
  clearance=min(clearance,sep);
  if(sep<3.6f)safety=min(safety,len(pos-frame(pos.z).p)-r*place.span);
 }
 creature.push_back({ext(pos,r*place.span),ext(c,sat(a*place.blend))});
}
void breach(float t){
 if(t>11.5f&&t<18.75f){
  float dt=t-14.67f;
  V lateral=norm(V{1.f,0.f,.243f});
  V side=crossv(lateral,V{0.f,1.f,0.f});
  float pitch=atanf(.085f-.86f*dt)+.085f*sinf(2.68f*dt);
  float roll=.30f*sinf(2.35f*dt-.22f)-.112f;
  V x=lateral*cosf(pitch)+V{0.f,sinf(pitch),0.f};
  V y=crossv(side,x)*cosf(roll)+side*sinf(roll);
  V c=V{6.6f+15.1f*dt-10.5f*ss(.01f,-1.89f,dt),15.38f-6.1f*dt*dt,258.1f+3.62f*dt};
  place={c,x,y,crossv(x,y),40.f,ss(11.5f,12.7f,t)*ss(18.75f,17.22f,t)};
  whale(t-12.9f);
 }
}
void giants(float t,const View &v){
 creature.clear();sorted.clear();
 if(t>4.5f&&t<9.6f){
  float dt=t-6.95f;
  auto base=camera(6.95f,1920,960,0,0);
  V f=base.f.xyz,r=base.r.xyz,u=base.u.xyz;
  V c=base.pos.xyz+f*(24.3f-2.9f*dt)+r*(-1.15f-3.8f*dt)+u*(9.30f+1.48f*dt+3.1f*ss(.1f,-1.45f,dt));
  V z=norm(f+1.05f*u+.175f*r);
  V x=norm(crossv(u+.087f*r,z));
  place={c,x,crossv(z,x),z,29.8f,ss(4.5f,5.8f,t)*ss(9.6f,9.0f,t)};
  manta(.81f*dt+.28f);
 }
 if(t>11.5f){
    if(!probeGiants&&splash::jets.empty()){
      splash::capture=true;
      for(int k=311;k<=506;k++){
        splash::serial=0;splash::clock=k/27.f;
        breach(splash::clock);
      }
      splash::capture=false;
    }
    breach(t);
    if(!probeGiants)splash::show(t,creature);
 }
 if(creature.empty()||probeGiants)return;
 constexpr int nb=6200;
 auto bin=[&](const Drop &d){return clamp(int((90-simd_dot(d.p.xyz-v.pos.xyz,v.f.xyz))*68),0,nb-1);};
 int head[nb+1]={};
 for(auto &p:creature)head[bin(p)+1]++;
 for(int i=1;i<=nb;i++)head[i]+=head[i-1];
 sorted.resize(creature.size());for(auto &p:creature)sorted[head[bin(p)]++]=p;
}
