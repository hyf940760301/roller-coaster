#pragma once
#include <algorithm>
#include <simd/simd.h>
#include <cmath>
#include <vector>
#include <cstdio>
#include <random>
using V=simd_float3;
using V4=simd_float4;
using namespace std;
constexpr float inkPi=3.141592654f;
inline float sat(float x){return min(max(x,0.f),1.f);}
inline float ss(float a,float b,float x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}
inline V mixv(V a,V b,float t){return a+(b-a)*t;}
inline V norm(V a){return simd_normalize(a);}
inline float len(V a){return simd_length(a);}
inline V crossv(V a,V b){return simd_cross(a,b);}
inline V4 ext(V a,float w=0){return V4{a.x,a.y,a.z,w};}
inline V rgb(int x){V y=V{float(x>>16&255),float(x>>8&255),float(x&255)}/255.f;return y*y;}
struct Frame{V p,r,u,f;};
V center(float z){
 static const float k[][2]={{-12,0},{-6,2},{-2,3},{0,5},{1,8},{3,9},{7,6},{10,-5},{6,-14},{-3,-16},{-10,-12},{-11,-4},{-5,4},{5,7},{14,5},{16,-1},{10,-6},{1,-7},{-5,-4},{-6,3},{-4,9},{1,12},{4,11},{10,4.1},{13,-2.15},{9,-1.72},{5.6,-1.42},{2.7,-1.42},{-.15,-1.42},{-3.0,-1.42},{-5.85,-1.42},{-8.7,-1.42},{-11.55,-1.42},{-14.4,-1.42},{-17.25,-1.42}};
 float f=z/12.f+3;int i=clamp((int)floorf(f),1,32);float t=sat(f-i);
 V p=V{0,0,z};for(int j=0;j<2;j++){
  float a=k[i-1][j],b=k[i][j],c=k[i+1][j],d=k[i+2][j];
  p[j]=((1-t)*(1-t)*(1-t)*a+(4-6*t*t+3*t*t*t)*b+(1+3*t+3*t*t-3*t*t*t)*c+t*t*t*d)/6;
 }
 return p;
}
float vref(float z){float y=center(z).y;return sqrtf(100+15.0f*max(0.f,9.f-y));}
V fwd(float z){return norm(center(z+.1f)-center(z-.1f));}
Frame frame(float z,float banking=1){
 V p=center(z),f=fwd(z),r=norm(crossv(V{0,1,0},f)),u=crossv(f,r);
 float curv=simd_dot(fwd(z+5)-fwd(z-5),r)/len(center(z+5)-center(z-5));
 float roll=atanf(curv*vref(z)*vref(z)/10.f)*.93f*banking*(1.f-ss(248,264,z));
 return {p,r*cosf(roll)-u*sinf(roll),u*cosf(roll)+r*sinf(roll),f};
}
const int S=12001;
float lenZ[S],timeZ[S];
float fromZ(float z,const float*tab){float p=clamp(z*40,0.f,float(S-1.01));int i=int(p);return tab[i]+(p-i)*(tab[i+1]-tab[i]);}
float lookup(float x,const float*tab){
 if(x<0)return x*0.025/(tab[1]-tab[0]);
 int k=clamp((int)(lower_bound(tab,tab+S,x)-tab),1,S-1);
 return (k-1+(x-tab[k-1])/(tab[k]-tab[k-1]))*.025f;
}
// Time integral of the smooth release and magnetic braking curves.
float brake(float t){return ss(17.33f,19.43f,t);}
float rideTime(float t){
 if(t<=0.f)return 0.f;
 if(t<1.f){float x=1.f-t;return t-.5f+.5f*x*x*x*(2.f-x);}
 if(t<6.f)return t-.5f+.5f*ss(1.f,6.f,t);
 if(t<17.33f)return t;
 float u=sat((t-17.33f)/2.10f);
 return 17.33f+2.10f*(u-u*u*u*(1.f-.5f*u));
}
float zt(float t){return lookup(rideTime(t),timeZ);}
float zl(float d){return lookup(d,lenZ);}
void initpath(){
 for(int i=1;i<S;i++){float z=i*.025f,d=len(center(z)-center(z-.025f));lenZ[i]=lenZ[i-1]+d;timeZ[i]=timeZ[i-1]+d/vref(z);}
 float factor=15.f/fromZ(218,timeZ);
 for(float &x:timeZ)x*=factor;
}
struct alignas(16) View{V4 pos,r,u,f,res,sun,settings;};
View camera(float t,int w,int h,float dx,float dy){
 float z=zt(t),s=fromZ(z,lenZ);
 Frame a=frame(z,.82f);
 float shake=ss(0,.7,t)*(1-brake(t));
 V pos=a.p+(a.u*(.025f*sinf(t*6.3f)) +a.r*(.08f*cosf(t*1.7f)))*shake;
 float pace=sat((vref(z)-10.f)/12.f)*shake;
 V f=norm(mixv(a.f,norm(center(zl(s+7.7f))-a.p),.6f)-a.u*(.155f+.048f*pace)+a.r*(.037f*sinf(t*1.4f)*shake));
 V r=norm(crossv(a.u,f)),u=crossv(f,r);
 float fov=90+pace*9-4*ss(12,15,t)-8*brake(t);
 return {ext(pos,t),ext(r,dx),ext(u,dy),ext(f,tanf(fov*inkPi/360)),V4{float(w),float(h),float(h)/w,pace},ext(norm(V{.40f,.28f,1.f}),0),V4{z,s,0,0}};
}
// The gaze rises separately from the car body and mounted locomotion frame.
View gaze(float t,int w,int h,float dx,float dy){
 auto c=camera(t,w,h,dx,dy);
 auto cue=[&](float t0,float a,float b){return ss(t0-a,t0,t)*ss(t0+b,t0,t);};
 float tilt=-.084f*cue(13.43f,.72f,.82f)+.054f*cue(1.4,1.9,1.4)+.195f*cue(4.08,1.2,.9)+.324f*cue(7.41,1.42,1.47)+.159f*cue(10.85,1.08,1.12)+.245f*cue(15.16f,1.83f,1.95f)+.210f*cue(16.37f,1.3f,1.03f)+.175f*ss(17.f,19.47f,t);
 // Look into the breach, follow the descending fluke, then return to track.
 float lock=ss(12.95f,14.36f,t)*ss(17.94f,16.32f,t);
 float pan=-.22f*cue(13.54f,.82f,1.36f)+lock*(-.225f+.412f*ss(14.54f,16.16f,t))+.058f*brake(t);
 V r0=c.r.xyz,f0=c.f.xyz;
 c.r.xyz=r0*cosf(pan)-f0*sinf(pan);
 c.f.xyz=f0*cosf(pan)+r0*sinf(pan);
 V u=c.u.xyz,f=c.f.xyz;
 c.u.xyz=u*cosf(tilt)-f*sinf(tilt);
 c.f.xyz=u*sinf(tilt)+f*cosf(tilt);
 return c;
}
