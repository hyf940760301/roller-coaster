// Standalone CPU checker: clang++ -std=c++17 -O3 checkfish.cpp -o /tmp/checkfish && /tmp/checkfish 60
// argv: sampling Hz, optional t0:height:right:forward offsets (hero's local camera frame).
#include "route.h"
#include <map>
#include <string>
void Ktri(V,V,V,V,V,V,V,V,V,float,float,float);
#include "koi.h"
static void capture(float,int,int);
#define koi capture
#include "world.h"
#undef koi

float dotf(V a,V b){return simd_dot(a,b);}
float sqrlen(V v){return dotf(v,v);}
struct Box{
  V lo={1e9f,1e9f,1e9f},hi=-lo;
  void add(V p){lo=simd_min(lo,p);hi=simd_max(hi,p);}
  bool overlaps(const Box&o)const{return !simd_any((hi<o.lo)|(lo>o.hi));}
  bool near(V p,float r)const{return sqrlen(simd_clamp(p,lo,hi)-p)<=r*r;}
};
struct Tri{
  V a,b,c; Box bounds;
  Tri(const vector<Vert>&v,int i):a(v[i].p.xyz),b(v[i+1].p.xyz),c(v[i+2].p.xyz){bounds.add(a);bounds.add(b);bounds.add(c);}
  // Intersect segment p..q with triangle using barycentric coordinates.
  bool cuts(V p,V q)const{
    V d=q-p,ab=b-a,ac=c-a,h=crossv(d,ac);float det=dotf(ab,h);
    if(fabsf(det)<1e-13f)return false;
    float inv=1.f/det;V s=p-a;float u=dotf(s,h)*inv;
    if(u<0||u>1)return false;
    V j=crossv(s,ab);float v=dotf(d,j)*inv;
    if(v<0||v+u>1)return false;
    float t=dotf(ac,j)*inv; return t>=0&&t<=1;
  }
  bool hits(const Tri&o)const{
    if(!bounds.overlaps(o.bounds))return false;
    return cuts(o.a,o.b)||cuts(o.b,o.c)||cuts(o.c,o.a)||o.cuts(a,b)||o.cuts(b,c)||o.cuts(c,a);
  }
  float dist2(V x)const{
    V ab=b-a,bc=c-b,ca=a-c,n=crossv(ab,c-a);
    if(dotf(crossv(ab,x-a),n)>=0&&dotf(crossv(bc,x-b),n)>=0&&dotf(crossv(ca,x-c),n)>=0&&sqrlen(n)>1e-22f){
      float h=dotf(n,x-a);return h*h/sqrlen(n);
    }
    auto seg=[&](V y,V d){return sqrlen(y-x+d*sat(dotf(x-y,d)/max(1e-22f,sqrlen(d))));};
    return min(seg(a,ab),min(seg(b,bc),seg(c,ca)));
  }
};
vector<Tri> tris;
struct Node{
  Box b;int l=-1,r=-1,first,end;
};
vector<Node> nodes;
int buildTree(int i,int j){
  int n=nodes.size();nodes.emplace_back();
  Box b;
  for(int k=i;k<j;k++){b.add(tris[k].bounds.lo);b.add(tris[k].bounds.hi);}
  nodes[n].b=b;nodes[n].first=i;nodes[n].end=j;
  if(j-i>8){
    V d=b.hi-b.lo;int axis=d.x>d.y?0:1;if(d.z>d[axis])axis=2;
    int mid=(i+j)/2;
    nth_element(tris.begin()+i,tris.begin()+mid,tris.begin()+j,[axis](const Tri&a,const Tri&b){
      return a.bounds.lo[axis]+a.bounds.hi[axis]<b.bounds.lo[axis]+b.bounds.hi[axis];
    });
    nodes[n].l=buildTree(i,mid);nodes[n].r=buildTree(mid,j);
  }
  return n;
}
bool trackNear(V p,float r,int i=0){
  const Node& n=nodes[i];if(!n.b.near(p,r))return false;
  if(n.l<0)return true;
  return trackNear(p,r,n.l)||trackNear(p,r,n.r);
}
bool trackHit(const Tri&t,int i=0){
  const Node& n=nodes[i];if(!n.b.overlaps(t.bounds))return false;
  if(n.l>=0)return trackHit(t,n.l)||trackHit(t,n.r);
  for(int j=n.first;j<n.end;j++)if(t.hits(tris[j]))return true;
  return false;
}
struct Stats{
  float nearest=1e6f,nearestTime=0;
  int count=0;
  vector<pair<int,int>> rail,cam,close;
};
map<int,Stats> results;
map<int,V> shift;
View cam;
int stepIndex,hz;
float timeNow;
void addHit(vector<pair<int,int>>&v){
  if(v.empty()||v.back().second+1<stepIndex)v.emplace_back(stepIndex,stepIndex);
  else v.back().second=stepIndex;
}
void capture(float phase,int quality,int variant){
  int id=quality==2?int(lroundf(100*(phase-3.4f*rideTime(timeNow)))):-1;
  if(shift.count(id))Kp+=shift[id];
  auto &s=results[id];s.count++;
  float radius=.96f*Kscale;
  bool checkRail=trackNear(Kp,radius);
  V eye=cam.pos.xyz;
  float mind=len(Kp-eye)-radius;
  if(!checkRail&&mind>max(1.f,s.nearest))return;
  fish.clear();koi(phase,quality,variant);
  bool hit=false;
  float dmin=s.nearest*s.nearest;
  bool checkCam=mind<max(1.f,s.nearest);
  if(checkCam)dmin=max(dmin,1.00001f);
  float actual=1e10f;
  for(int i=0;i<int(fish.size());i+=3){
    Tri tri(fish,i);
    if(checkRail&&!hit&&trackHit(tri))hit=true;
    if(checkCam&&tri.bounds.near(eye,sqrtf(dmin))){
      actual=min(actual,tri.dist2(eye)); dmin=min(dmin,actual);
    }
    if(hit&&!checkCam)break;
  }
  if(hit)addHit(s.rail);
  float dist=sqrtf(actual);
  if(dist<s.nearest){s.nearest=dist;s.nearestTime=timeNow;}
  // A 0.13 m sphere encloses the entire near clip rectangle, incl. all FOV & jitter.
  if(dist<.13f)addHit(s.cam);
  if(dist<1.f)addHit(s.close);
}
int main(int argc,char**argv){
  initpath();buildTrack();tris.reserve(geometry.size()/3);
  for(int i=0;i<int(geometry.size());i+=3)tris.emplace_back(geometry,i);
  buildTree(0,tris.size());
  hz=argc>1?max(1,atoi(argv[1])):60;
  for(int i=2;i<argc;i++){
    float t=0,h=0,r=0,d=0;if(sscanf(argv[i],"%f:%f:%f:%f",&t,&h,&r,&d)<2)return 1;
    auto v=camera(t,1920,960,0,0);
    shift[int(lroundf(t*100))]=h*v.u.xyz+r*v.r.xyz+d*v.f.xyz;
  }
  for(stepIndex=0;stepIndex<=hz*20;stepIndex++){
    timeNow=stepIndex/float(hz);cam=camera(timeNow,1920,960,0,0);makeFish(timeNow);
  }
  for(auto &kv:results){
    auto &s=kv.second;
    if(kv.first<0)printf("school");else printf("hero %.2f",kv.first*.01);
    printf("  n=%d minEye=%.3f @ %.3f",s.count,s.nearest,s.nearestTime);
    auto events=[&](const char*name,auto&v){printf(" %s=",name);if(v.empty())printf("-");for(auto p:v)printf("[%.3f,%.3f]",double(p.first)/hz,double(p.second)/hz);};
    events("track",s.rail);events("eye",s.cam);events("<1m",s.close);puts("");
  }
}
