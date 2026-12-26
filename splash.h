#pragma once
// First crossing of each sampled skin grain through the sea plane.
// Pre-solve once so a spray grain has one launch position and ballistic arc.
namespace splash {
struct Jet{V o,v,tint; float born,r,a;};
vector<Jet> jets;
vector<V> previous;
Rng randWave{44751463};
bool capture=false;
int serial=0;
float clock=0;
void record(V p,float a){
 int k=serial++;
 if(k%3)return;
 k/=3;
 if(k>=(int)previous.size()){previous.push_back(p);return;}
 V prev=previous[k];previous[k]=p;
 float A=prev.y+4,B=p.y+4;
 if(a<.18f||A*B>0||fabsf(B-A)<.007f)return;
 float f=A/(A-B);
 V o=mixv(prev,p,f);
 float born=clock-(1-f)/27;
 auto rnd=[](){return randWave.r();};
 float u=rnd(),v=rnd();
 float angle=rnd()*6.28319f;
 float burst=.54f+.23f*sinf(o.x*1.31f+o.z*1.9f)+.22f*sinf(o.z*2.8f-o.x*.46f);
 float scale=clamp(fabsf(B-A)*1.16f,.12f,1.1f);
 float speed=(1.9f+3.f*rnd())*(.44f+.67f*burst);
 float y=(A>0?1.1f:.93f)*(.59f+.43f*scale)*(2.9f+(3.8f+7.86f*burst)*u*u);
 V dir={cosf(angle)*speed+1.75f,y,sinf(angle)*speed};
 V ink=mixv(rgb(0x014883),rgb(0x00D6CA),.19f+.7f*burst);
 V tip=v<.2f?V{3.9f,1.56f,.37f}:V{.86f,1.37f,1.66f};
 V col=mixv(ink,tip,ss(.46f,1.01f,u));
 if(v<.03f)col=V{4.f,3.72f,1.56f};
 float size=.011f+.042f*rnd();
 if(k%5==0)size*=2.3f;
 jets.push_back({o,dir,col,born,size,.32f+.48f*rnd()});
}
void show(float t,vector<Drop>&out){
 for(const auto &j:jets){
  float age=t-j.born;
  if(age<=0||age>2.45f)continue;
  V p=j.o+j.v*age;
  p.y-=5.92f*age*age;
  if(p.y< -4.02f)continue;
  float h=p.y+4;
  float alpha=j.a*ss(.0f,.05f,h)*ss(2.5f,1.82f,age);
  if(h>.45f)alpha*=ss(2.3f,3.6f,len(p-center(p.z)));
  out.push_back({ext(p,j.r*(1.f-.25f*age)),ext(j.tint,alpha)});
 }
}
}
